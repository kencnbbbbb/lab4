package main

import (
	"fmt"
	"os"
)

func main() {
	defer func() {
		if err := recover(); err != nil {
			fmt.Fprintln(os.Stderr, "Ошибка:", err)
			os.Exit(2)
		}
	}()
	args := os.Args[1:]
	if len(args) == 2 && args[0] == "--kernel" {
		lanes := makeLanes(4, 1000)
		r := runRace(args[1], lanes)
		validateRace(r, lanes)
		fmt.Printf("OK events=%d internal_ms=%.6f\n", len(r.Events), r.MS)
		return
	}
	run := func(choice int) {
		switch choice {
		case 1:
			raceTask()
		case 2:
			studentsTask()
		case 3:
			philosophersTask()
		}
	}
	if len(args) == 1 {
		require(args[0] == "1" || args[0] == "2" || args[0] == "3", "Использование: lab4_go [1|2|3] или --kernel MODE")
		run(int(args[0][0] - '0'))
		return
	}
	require(len(args) == 0, "Неверные аргументы")
	for {
		choice := number("ЛР4 — Беляков Максим, АБ-522\n1 — гонка ASCII\n2 — успеваемость (вариант 5)\n3 — философы (вариант 2)\n0 — выход", 0, 3)
		if choice == 0 {
			return
		}
		run(choice)
	}
}
