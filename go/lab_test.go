package main

import (
	"fmt"
	"testing"
)

func mustReject(t *testing.T, f func()) {
	t.Helper()
	defer func() {
		if recover() == nil {
			t.Fatal("некорректное значение принято")
		}
	}()
	f()
}
func TestRace(t *testing.T) {
	for _, p := range []int{1, 2, 4, 8} {
		for _, mode := range raceModes {
			t.Run(fmt.Sprintf("%s/P%d", mode, p), func(t *testing.T) { lanes := makeLanes(p, 37); validateRace(runRace(mode, lanes), lanes) })
		}
	}
	lanes := makeLanes(2, 3)
	bad := runRace("Mutex", lanes)
	bad.Events = bad.Events[:len(bad.Events)-1]
	mustReject(t, func() { validateRace(bad, lanes) })
	bad = runRace("Mutex", lanes)
	bad.Events[0].Symbol = ' '
	mustReject(t, func() { validateRace(bad, lanes) })
	mustReject(t, func() { makeLanes(0, 1) })
	mustReject(t, func() { makeLanes(64, 100000) })
	mustReject(t, func() { runRace("unknown", lanes) })
}
func TestStudents(t *testing.T) {
	sample := []Student{
		{"Иванов Иван", "АБ-522", []SessionResult{{1, "Программирование", 5}, {1, "Математика", 4}, {2, "Физика", 2}}},
		{"Петров Пётр", "АБ-522", []SessionResult{{1, "Физика", 3}}},
		{"Сидорова Анна", "АБ-521", []SessionResult{{1, "Программирование", 2}}},
		{"Смирнова Ольга", "АБ-522", nil},
	}
	if sequential(sample, "АБ-522", 1) != (Performance{12, 3}) {
		t.Fatal("неверная формула среднего")
	}
	for _, p := range []int{1, 2, 8, 64} {
		if parallel(sample, "АБ-522", 1, p) != (Performance{12, 3}) {
			t.Fatal("ручной пример")
		}
	}
	if parallel(nil, "АБ-522", 1, 4) != (Performance{}) {
		t.Fatal("пустой массив")
	}
	if parallel(sample, "нет", 1, 4) != (Performance{}) {
		t.Fatal("нет группы")
	}
	if parallel(sample, "АБ-522", 12, 4) != (Performance{}) {
		t.Fatal("нет семестра")
	}
	for seed := uint32(1); seed <= 20; seed++ {
		data := generateStudents(101+int(seed), seed)
		ref := Performance{}
		for _, s := range data {
			for _, e := range s.Sessions {
				if s.Group == "АБ-522" && e.Semester == 1 {
					ref.Sum += int64(e.Grade)
					ref.Count++
				}
			}
		}
		if sequential(data, "АБ-522", 1) != ref || parallel(data, "АБ-522", 1, 7) != ref {
			t.Fatal("случайный пример", seed)
		}
	}
	mustReject(t, func() { parallel(sample, "АБ-522", 1, 0) })
	mustReject(t, func() { parallel(sample, "АБ-522", 0, 4) })
	mustReject(t, func() { generateStudents(-1, 42) })
}
func TestPhilosophers(t *testing.T) {
	for _, n := range []int{2, 3, 5, 8, 32} {
		for _, rounds := range []int{1, 7, 30} {
			t.Run(fmt.Sprintf("N%d/R%d", n, rounds), func(t *testing.T) { d := dine(n, rounds, 0, 0); validateDining(d, n, rounds) })
		}
	}
	d := dine(5, 3, 1, 1)
	validateDining(d, 5, 3)
	d.Meals[0] = 0
	mustReject(t, func() { validateDining(d, 5, 3) })
	mustReject(t, func() { dine(1, 1, 0, 0) })
	mustReject(t, func() { dine(5, 0, 0, 0) })
}
func BenchmarkRace(b *testing.B) {
	lanes := makeLanes(4, 1000)
	for _, mode := range raceModes {
		b.Run(mode, func(b *testing.B) {
			b.ReportAllocs()
			var last RaceResult
			for i := 0; i < b.N; i++ {
				last = runRace(mode, lanes)
			}
			b.StopTimer()
			validateRace(last, lanes)
		})
	}
}
