package main

import (
	"fmt"
	"runtime"
	"sync"
	"sync/atomic"
	"time"
)

var raceModes = []string{"Mutex", "Semaphore", "Barrier", "SpinLock", "SpinWait", "Monitor"}

type Event struct {
	Worker, Step int
	Symbol       byte
}
type RaceResult struct {
	MS     float64
	Events []Event
}
type Barrier struct {
	mutex                     sync.Mutex
	changed                   *sync.Cond
	size, arrived, generation int
}

func newBarrier(size int) *Barrier {
	b := &Barrier{size: size}
	b.changed = sync.NewCond(&b.mutex)
	return b
}
func (b *Barrier) wait() {
	b.mutex.Lock()
	defer b.mutex.Unlock()
	generation := b.generation
	b.arrived++
	if b.arrived == b.size {
		b.arrived = 0
		b.generation++
		b.changed.Broadcast()
	} else {
		for generation == b.generation {
			b.changed.Wait()
		}
	}
}

type SpinLock struct{ busy atomic.Uint32 }

func (s *SpinLock) Lock() {
	for !s.busy.CompareAndSwap(0, 1) {
	}
}
func (s *SpinLock) Unlock() { s.busy.Store(0) }

type SpinWait struct{ busy atomic.Uint32 }

func (s *SpinWait) Lock() {
	failures := 0
	for !s.busy.CompareAndSwap(0, 1) {
		failures++
		if failures < 16 {
			continue
		}
		if failures < 32 {
			runtime.Gosched()
		} else {
			time.Sleep(time.Microsecond)
		}
	}
}
func (s *SpinWait) Unlock() { s.busy.Store(0) }

// Монитор инкапсулирует данные и синхронизированный доступ.
type JournalMonitor struct {
	mutex  sync.Mutex
	events *[]Event
}

func (m *JournalMonitor) append(e Event) {
	m.mutex.Lock()
	*m.events = append(*m.events, e)
	m.mutex.Unlock()
}
func makeLanes(participants, length int) [][]byte {
	require(participants >= 1 && participants <= 64 && length >= 1 && length <= 100000 && participants*length <= 2000000, "Неверный размер гонки (не более 2 млн событий)")
	seed := uint32(42)
	lanes := make([][]byte, participants)
	for id := range lanes {
		lanes[id] = make([]byte, length)
		for step := range lanes[id] {
			lanes[id][step] = byte(33 + nextRandom(&seed)%94)
		}
	}
	return lanes
}
func runRace(mode string, lanes [][]byte) RaceResult {
	known := false
	for _, name := range raceModes {
		known = known || mode == name
	}
	require(known, "Неизвестный примитив")
	require(len(lanes) > 0 && len(lanes) <= 64 && len(lanes[0]) > 0, "Пустая гонка")
	p, length := len(lanes), len(lanes[0])
	for _, lane := range lanes {
		require(len(lane) == length, "Дорожки разной длины")
	}
	require(length <= 100000 && p*length <= 2000000, "Слишком много событий")
	result := RaceResult{Events: make([]Event, 0, p*length)}
	slots := make([]Event, p)
	var mutex sync.Mutex
	semaphore := make(chan struct{}, 1)
	semaphore <- struct{}{}
	var spin SpinLock
	var adaptive SpinWait
	monitor := JournalMonitor{events: &result.Events}
	start, phase := newBarrier(p), newBarrier(p)
	var workers sync.WaitGroup
	workers.Add(p)
	begin := time.Now() // Включены запуск горутин, общий старт, работа и ожидание.
	for id := 0; id < p; id++ {
		go func(id int) {
			defer workers.Done()
			start.wait()
			for step := 0; step < length; step++ {
				event := Event{id, step, lanes[id][step]}
				switch mode {
				case "Barrier":
					slots[id] = event
					phase.wait()
					if id == 0 {
						result.Events = append(result.Events, slots...)
					}
					phase.wait()
				case "Mutex":
					mutex.Lock()
					result.Events = append(result.Events, event)
					mutex.Unlock()
				case "Semaphore":
					<-semaphore
					result.Events = append(result.Events, event)
					semaphore <- struct{}{}
				case "SpinLock":
					spin.Lock()
					result.Events = append(result.Events, event)
					spin.Unlock()
				case "SpinWait":
					adaptive.Lock()
					result.Events = append(result.Events, event)
					adaptive.Unlock()
				case "Monitor":
					monitor.append(event)
				}
			}
		}(id)
	}
	workers.Wait()
	result.MS = float64(time.Since(begin).Nanoseconds()) / 1e6
	return result
}
func validateRace(result RaceResult, lanes [][]byte) {
	require(len(lanes) > 0 && len(result.Events) == len(lanes)*len(lanes[0]), "Потеря событий")
	next := make([]int, len(lanes))
	for _, e := range result.Events {
		require(e.Worker >= 0 && e.Worker < len(lanes), "Неверный участник")
		require(e.Step == next[e.Worker] && e.Step < len(lanes[e.Worker]), "Нарушен порядок событий")
		require(e.Symbol == lanes[e.Worker][e.Step], "Повреждение символа")
		next[e.Worker]++
	}
}
func raceTask() {
	p := number("Число участников [1..64]:", 1, 64)
	length := number("Символов на дорожку [1..100000]:", 1, 100000)
	repeats := number("Повторов [1..20]:", 1, 20)
	lanes := makeLanes(p, length)
	fmt.Println("Дорожки ASCII (префикс до 48 символов), seed=42:")
	for id, lane := range lanes {
		fmt.Printf("P%d |%s|\n", id, lane[:min(length, 48)])
	}
	fmt.Println("MODE       MEDIAN_MS     MIN_MS        MAX_MS        EVENTS CHECK")
	for _, mode := range raceModes {
		validateRace(runRace(mode, lanes), lanes)
		times := make([]float64, 0, repeats)
		var last RaceResult
		for k := 0; k < repeats; k++ {
			last = runRace(mode, lanes)
			validateRace(last, lanes)
			times = append(times, last.MS)
		}
		low, high := times[0], times[0]
		for _, v := range times {
			if v < low {
				low = v
			}
			if v > high {
				high = v
			}
		}
		fmt.Printf("%-11s%-14.6f%-14.6f%-14.6f%d OK\n", mode, median(times), low, high, len(last.Events))
		if length <= 32 && p <= 8 {
			fmt.Print("TRACE ")
			for _, e := range last.Events {
				fmt.Printf("P%d:%c ", e.Worker, e.Symbol)
			}
			fmt.Print("\nFINISH ")
			for _, e := range last.Events {
				if e.Step == length-1 {
					fmt.Printf("P%d ", e.Worker)
				}
			}
			fmt.Println()
		}
	}
	fmt.Println("Все события и порядок каждой дорожки проверены.")
}
