CC=gcc
CFLAGS=-Wall -Wextra -g -std=c11

.PHONY: all implicit explicit clean

all: implicit explicit

# build target 'implicit' (usa implicit_allocator.c)
OBJS_IMP = memory_driver.o implicit_allocator.o utils.o
implicit: $(OBJS_IMP)
	$(CC) $(CFLAGS) -o implicit $(OBJS_IMP)

# build target 'explicit' (usa explicit_allocator.c)
OBJS_EXP = memory_driver.o explicit_allocator.o utils.o
explicit: $(OBJS_EXP)
	$(CC) $(CFLAGS) -o explicit $(OBJS_EXP)

memory_driver.o: memory_driver.c allocator.h
	$(CC) $(CFLAGS) -c memory_driver.c

implicit_allocator.o: implicit_allocator.c allocator.h utils.h
	$(CC) $(CFLAGS) -c implicit_allocator.c

explicit_allocator.o: explicit.allocator.c allocator.h utils.h
	$(CC) $(CFLAGS) -c explicit.allocator.c -o explicit_allocator.o

utils.o: utils.c utils.h
	$(CC) $(CFLAGS) -c utils.c

clean:
	rm -f *.o implicit explicit