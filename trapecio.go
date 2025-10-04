package main

import (
	"fmt"
	"math"
	"os"
	"runtime"
	"strconv"
)

type Integrator struct {
	f func(float64) float64
}

func NewIntegrator(f func(float64) float64) *Integrator {
	return &Integrator{f: f}
}

func (I *Integrator) integrateParallel(a, b float64, n, workers int) float64 {
	if n <= 0 {
		return 0.0
	}
	h := (b - a) / float64(n)
	if n == 1 {
		return h * ((I.f(a) + I.f(b)) / 2.0)
	}

	internal := n - 1
	w := workers
	if w > internal {
		w = internal
	}
	if w <= 0 {
		// si no hay trabajo, hacerlo secuencial
		s := 0.0
		for i := 1; i <= internal; i++ {
			x := a + float64(i)*h
			s += I.f(x)
		}
		return h * ((I.f(a)+I.f(b))/2.0 + s)
	}

	results := make(chan float64, w)
	for t := 0; t < w; t++ {
		start := 1 + (t*internal)/w
		end := 1 + ((t+1)*internal)/w - 1
		go func(s, e int) {
			sum := 0.0
			for i := s; i <= e; i++ {
				x := a + float64(i)*h
				sum += I.f(x)
			}
			results <- sum
		}(start, end)
	}

	sumInternal := 0.0
	for i := 0; i < w; i++ {
		sumInternal += <-results
	}
	// no es necesario close(results) porque lectores ya terminaron
	return h * ((I.f(a)+I.f(b))/2.0 + sumInternal)
}

func main() {
	// función ejemplo
	f := func(x float64) float64 {
		return 2.0*x*x + 3.0*x + 0.5
	}

	a := 2.0
	b := 20.0
	Nmax := 1000000
	workers := runtime.NumCPU()
	eps := 1e-12

	// argumentos desde la línea de comandos (opcional)
	args := os.Args[1:]
	if len(args) >= 1 {
		if v, err := strconv.ParseFloat(args[0], 64); err == nil {
			a = v
		}
	}
	if len(args) >= 2 {
		if v, err := strconv.ParseFloat(args[1], 64); err == nil {
			b = v
		}
	}
	if len(args) >= 3 {
		if v, err := strconv.Atoi(args[2]); err == nil {
			Nmax = v
		}
	}
	if len(args) >= 4 {
		if v, err := strconv.Atoi(args[3]); err == nil {
			workers = v
		}
	}
	if len(args) >= 5 {
		if v, err := strconv.ParseFloat(args[4], 64); err == nil {
			eps = v
		}
	}

	integrator := NewIntegrator(f)
	prev := math.NaN()

	for n := 1; n <= Nmax; n++ {
		val := integrator.integrateParallel(a, b, n, workers)

		if n%50 == 0 {
			fmt.Printf("n=%d -> %.12f\n", n, val)
		}

		if !math.IsNaN(prev) && math.Abs(val-prev) < eps {
			fmt.Printf("Valor repetido (eps=%.2e) en n=%d\n", eps, n)
			break
		}
		prev = val
	}
}
