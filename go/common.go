package main

import (
	"bufio"
	"fmt"
	"os"
	"sort"
	"strconv"
	"strings"
)

var input = bufio.NewReader(os.Stdin)

func require(ok bool, message string) {
	if !ok {
		panic(message)
	}
}
func text(prompt string) string {
	fmt.Println(prompt)
	value, err := input.ReadString('\n')
	require(err == nil || len(value) > 0, "Неожиданный конец ввода")
	value = strings.TrimSpace(value)
	require(len(value) > 0 && len(value) <= 512, "Нужна непустая строка длиной до 512 байт")
	return value
}
func number(prompt string, low, high int) int {
	value, err := strconv.Atoi(text(prompt))
	require(err == nil && value >= low && value <= high, fmt.Sprintf("Ожидается целое число от %d до %d", low, high))
	return value
}
func nextRandom(state *uint32) uint32 {
	*state ^= *state << 13
	*state ^= *state >> 17
	*state ^= *state << 5
	return *state
}
func median(values []float64) float64 {
	copyValues := append([]float64(nil), values...)
	sort.Float64s(copyValues)
	n := len(copyValues)
	if n%2 == 1 {
		return copyValues[n/2]
	}
	return (copyValues[n/2-1] + copyValues[n/2]) / 2
}
func min(a, b int) int {
	if a < b {
		return a
	}
	return b
}
