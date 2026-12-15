package main

import (
	"fmt"
	"sync"
	"time"
)

type SessionResult struct {
	Semester   int
	Discipline string
	Grade      int
}
type Student struct {
	FullName, Group string
	Sessions        []SessionResult
}
type Performance struct{ Sum, Count int64 }

func generateStudents(size int, seed uint32) []Student {
	require(size >= 0 && size <= 500000 && seed != 0, "Неверный размер массива или seed")
	subjects := []string{"Программирование", "Математика", "Физика", "История"}
	data := make([]Student, size)
	for i := range data {
		s := Student{FullName: fmt.Sprintf("Студент %d", i+1), Group: fmt.Sprintf("АБ-%d", 521+nextRandom(&seed)%3), Sessions: make([]SessionResult, 0, 8)}
		for semester := 1; semester <= 2; semester++ {
			for _, subject := range subjects {
				s.Sessions = append(s.Sessions, SessionResult{semester, subject, int(2 + nextRandom(&seed)%4)})
			}
		}
		data[i] = s
	}
	return data
}
func queryCheck(group string, semester int) {
	require(len(group) > 0 && len(group) <= 512 && semester >= 1 && semester <= 12, "Неверная группа или семестр")
}
func rangePerformance(data []Student, group string, semester, first, last int) Performance {
	result := Performance{}
	for i := first; i < last; i++ {
		if data[i].Group == group {
			for _, exam := range data[i].Sessions {
				if exam.Semester == semester {
					result.Sum += int64(exam.Grade)
					result.Count++
				}
			}
		}
	}
	return result
}
func sequential(data []Student, group string, semester int) Performance {
	queryCheck(group, semester)
	return rangePerformance(data, group, semester, 0, len(data))
}
func parallel(data []Student, group string, semester, workers int) Performance {
	queryCheck(group, semester)
	require(workers >= 1 && workers <= 64, "Работников должно быть от 1 до 64")
	if len(data) == 0 {
		return Performance{}
	}
	p := min(workers, len(data))
	partial := make([]Performance, p)
	var wg sync.WaitGroup
	wg.Add(p)
	for id := 0; id < p; id++ {
		go func(id int) {
			defer wg.Done()
			partial[id] = rangePerformance(data, group, semester, len(data)*id/p, len(data)*(id+1)/p)
		}(id)
	}
	wg.Wait()
	answer := Performance{}
	for _, value := range partial {
		answer.Sum += value.Sum
		answer.Count += value.Count
	}
	return answer
}
func studentsTask() {
	mode := number("Данные: 1 - ручной ввод, 2 - генерация:", 1, 2)
	n := number("Число студентов [0..500000]:", 0, 500000)
	workers := number("Число работников [1..64]:", 1, 64)
	var data []Student
	if mode == 2 {
		data = generateStudents(n, 42)
	} else {
		data = make([]Student, 0, n)
		total := 0
		for i := 0; i < n; i++ {
			s := Student{FullName: text("ФИО студента:"), Group: text("Группа:")}
			k := number("Число результатов сессий [0..100]:", 0, 100)
			total += k
			require(total <= 4000000, "Превышено 4 млн результатов")
			s.Sessions = make([]SessionResult, 0, k)
			for j := 0; j < k; j++ {
				semester := number("Семестр [1..12]:", 1, 12)
				discipline := text("Дисциплина:")
				grade := number("Оценка [2..5]:", 2, 5)
				s.Sessions = append(s.Sessions, SessionResult{semester, discipline, grade})
			}
			data = append(data, s)
		}
	}
	group := text("Группа для запроса:")
	semester := number("Семестр для запроса [1..12]:", 1, 12)
	repeats := number("Повторов измерения [1..20]:", 1, 20)
	var seq, par Performance
	seqTimes, parTimes := make([]float64, 0, repeats), make([]float64, 0, repeats)
	sequential(data, group, semester)
	parallel(data, group, semester, workers)
	measureSeq := func() {
		begin := time.Now()
		seq = sequential(data, group, semester)
		seqTimes = append(seqTimes, float64(time.Since(begin).Nanoseconds())/1e6)
	}
	measurePar := func() {
		begin := time.Now()
		par = parallel(data, group, semester, workers)
		parTimes = append(parTimes, float64(time.Since(begin).Nanoseconds())/1e6)
	}
	for k := 0; k < repeats; k++ {
		if k%2 == 0 {
			measureSeq()
			measurePar()
		} else {
			measurePar()
			measureSeq()
		}
		require(seq == par, "Последовательный и параллельный результаты различаются")
	}
	ts, tp := median(seqTimes), median(parTimes)
	fmt.Printf("N=%d P=%d ACTIVE=%d GROUP=%s SEMESTER=%d\n", n, workers, min(workers, len(data)), group, semester)
	fmt.Printf("SEQ SUM=%d COUNT=%d MEDIAN_MS=%.6f\nPAR SUM=%d COUNT=%d MEDIAN_MS=%.6f\n", seq.Sum, seq.Count, ts, par.Sum, par.Count, tp)
	if seq.Count > 0 {
		fmt.Printf("AVERAGE=%.6f\n", float64(seq.Sum)/float64(seq.Count))
	} else {
		fmt.Println("NO_DATA: нет экзаменационных оценок; среднее не определено.")
	}
	if tp > 0 {
		fmt.Printf("MATCH=YES SPEEDUP=%.6f\n", ts/tp)
	} else {
		fmt.Println("MATCH=YES SPEEDUP=UNDEFINED")
	}
}
