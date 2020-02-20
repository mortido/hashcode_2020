#!/bin/bash
for task in b c d e f; do
	for cpu in $(seq 12); do
		cp data/${task}_* data.$cpu/
		./main data.$cpu/${task}_*.txt 2>&1 | grep IMPROVE &
		true
	done
done
wait

for task in b c d e f; do
	echo -n "Reducing task $task ... "
	./main data/${task}_*.txt data.*/${task}_*.out
done
