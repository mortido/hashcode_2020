#!/bin/bash
for task in b c d e f; do
	timeout 300 bash -c "
	while true; do
	echo task $task
	for cpu in $(seq 12 | xargs); do
		cp data/${task}_* data.\$cpu/
		./main data.\$cpu/${task}_*.txt 2>&1 | grep IMPROVE &
		true
	done
	wait
	done" &
done
wait

for task in b c d e f; do
	echo -n "Reducing task $task ... "
	./reduce data/${task}_*.txt data/${task}.out data.*/${task}_*.out
	echo
done
