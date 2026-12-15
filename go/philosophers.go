package main

import (
	"fmt"
	"sync"
	"time"
)

type DiningEvent struct {
	Philosopher, Round, State int
	Ticket                    uint
}
type DiningResult struct {
	Meals  []int
	Events []DiningEvent
	MS     float64
}

func dine(count, rounds, thinkMS, eatMS int) DiningResult {
	require(count >= 2 && count <= 32 && rounds >= 1 && rounds <= 1000 && thinkMS >= 0 && thinkMS <= 100 && eatMS >= 0 && eatMS <= 100, "Неверные параметры философов")
	result := DiningResult{Meals: make([]int, count), Events: make([]DiningEvent, 0, count*rounds*4)}
	owners := make([]int, count)
	for i := range owners {
		owners[i] = -1
	}
	queue := make([]int, 0, count)
	ticket := uint(0)
	var mutex sync.Mutex
	changed := sync.NewCond(&mutex)
	var wg sync.WaitGroup
	wg.Add(count)
	begin := time.Now()
	for id := 0; id < count; id++ {
		go func(id int) {
			defer wg.Done()
			left, right := id, (id+1)%count
			for round := 1; round <= rounds; round++ {
				mutex.Lock()
				result.Events = append(result.Events, DiningEvent{id, round, 0, 0})
				mutex.Unlock()
				time.Sleep(time.Duration(thinkMS) * time.Millisecond)
				mutex.Lock()
				ownTicket := ticket
				ticket++
				queue = append(queue, id)
				result.Events = append(result.Events, DiningEvent{id, round, 1, ownTicket})
				// Цикл обязателен: пробуждение само по себе не означает выполнения условия.
				for queue[0] != id || owners[left] >= 0 || owners[right] >= 0 {
					changed.Wait()
				}
				owners[left], owners[right] = id, id
				queue = queue[1:]
				result.Events = append(result.Events, DiningEvent{id, round, 2, ownTicket})
				mutex.Unlock()
				changed.Broadcast()
				time.Sleep(time.Duration(eatMS) * time.Millisecond)
				mutex.Lock()
				owners[left], owners[right] = -1, -1
				result.Meals[id]++
				result.Events = append(result.Events, DiningEvent{id, round, 0, ownTicket})
				mutex.Unlock()
				changed.Broadcast()
			}
		}(id)
	}
	wg.Wait()
	result.MS = float64(time.Since(begin).Nanoseconds()) / 1e6
	return result
}
func validateDining(result DiningResult, count, rounds int) {
	require(len(result.Meals) == count, "Неверное число философов")
	states := make([]int, count)
	owners := make([]int, count)
	meals := make([]int, count)
	expected := uint(0)
	for i := range owners {
		owners[i] = -1
	}
	for _, e := range result.Events {
		require(e.Philosopher >= 0 && e.Philosopher < count, "Неверный философ")
		id, right := e.Philosopher, (e.Philosopher+1)%count
		switch e.State {
		case 1:
			require(states[id] == 0, "Ожидание из неверного состояния")
		case 2:
			require(states[id] == 1 && owners[id] < 0 && owners[right] < 0, "Одновременное использование вилки")
			require(e.Ticket == expected, "Нарушен FIFO")
			expected++
			owners[id], owners[right] = id, id
		case 0:
			if states[id] == 2 {
				require(owners[id] == id && owners[right] == id, "Неверный владелец")
				owners[id], owners[right] = -1, -1
				meals[id]++
			} else {
				require(states[id] == 0, "Незавершённое ожидание")
			}
		default:
			panic("Неизвестное состояние")
		}
		states[id] = e.State
	}
	require(len(result.Events) == count*rounds*4, "Потеря переходов")
	for id := 0; id < count; id++ {
		require(meals[id] == rounds && result.Meals[id] == rounds && states[id] == 0 && owners[id] < 0, "Философ не завершил все циклы")
	}
}
func philosophersTask() {
	n := number("Число философов [2..32]:", 2, 32)
	rounds := number("Приёмов пищи [1..1000]:", 1, 1000)
	think := number("Размышление, мс [0..100]:", 0, 100)
	eat := number("Еда, мс [0..100]:", 0, 100)
	result := dine(n, rounds, think, eat)
	validateDining(result, n, rounds)
	names := []string{"THINK", "WAIT", "EAT"}
	fmt.Println("FIFO waiter; обе вилки выдаются одновременно")
	shown := min(24, len(result.Events))
	for _, e := range result.Events[:shown] {
		fmt.Printf("P%d round=%d %s", e.Philosopher, e.Round, names[e.State])
		if e.State != 0 {
			fmt.Printf(" ticket=%d", e.Ticket)
		}
		fmt.Println()
	}
	if shown < len(result.Events) {
		fmt.Printf("... всего переходов %d\n", len(result.Events))
	}
	fmt.Print("MEALS ")
	for id, meals := range result.Meals {
		fmt.Printf("P%d=%d ", id, meals)
	}
	fmt.Printf("\nFORKS=FREE FIFO=OK CHECK=OK TIME_MS=%.6f\n", result.MS)
}
