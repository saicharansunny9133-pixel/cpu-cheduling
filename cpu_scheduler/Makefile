CC     = gcc
CFLAGS = -O2 -Wall -Wextra

cpu_scheduler: cpu_scheduler.c
	$(CC) $(CFLAGS) -o $@ $<

run: cpu_scheduler
	./cpu_scheduler

clean:
	rm -f cpu_scheduler
