# SE3082 Lab 07 - MPI collective communication exercises
#
# Usage:
#   make                 Compile all six programs
#   make run             Run all programs with 4 MPI processes
#   make run NP=2        Run with 2 processes
#   make run NP=8        Run with 8 processes
#   make clean           Remove compiled executables

MPICC   ?= mpicc
MPIEXEC ?= mpiexec
NP      ?= 4
CFLAGS  ?= -O2 -Wall -Wextra -std=c11

PROGRAMS = \
	Exercise01/sum_bcast \
	Exercise02/sum_scatter \
	Exercise03/sum_gather \
	Exercise04/sum_reduce \
	Exercise05/sum_allreduce \
	Exercise06/sum_scan

.PHONY: all run clean

all: $(PROGRAMS)

Exercise01/sum_bcast: Exercise01/sum_bcast.c
	$(MPICC) $(CFLAGS) -o $@ $<

Exercise02/sum_scatter: Exercise02/sum_scatter.c
	$(MPICC) $(CFLAGS) -o $@ $<

Exercise03/sum_gather: Exercise03/sum_gather.c
	$(MPICC) $(CFLAGS) -o $@ $<

Exercise04/sum_reduce: Exercise04/sum_reduce.c
	$(MPICC) $(CFLAGS) -o $@ $<

Exercise05/sum_allreduce: Exercise05/sum_allreduce.c
	$(MPICC) $(CFLAGS) -o $@ $<

Exercise06/sum_scan: Exercise06/sum_scan.c
	$(MPICC) $(CFLAGS) -o $@ $<

run: all
	@set -e; \
	for program in $(PROGRAMS); do \
		echo ""; \
		echo "===== $$program (np=$(NP)) ====="; \
		$(MPIEXEC) -np $(NP) ./$$program; \
	done

clean:
	rm -f $(PROGRAMS)
