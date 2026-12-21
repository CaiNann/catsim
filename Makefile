CC      := gcc
CFLAGS  := -Wall -Wextra -O2 -g
LDLIBS  := -li2c -lgpiod -lm -ldl -lpthread

TARGET  := catsim
OBJS    := catsim.o miniaudio_impl.o

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $@ $(LDLIBS)

# Your code: rebuilt when the source or either header changes
catsim.o: catsim.c catsim.h miniaudio.h
	$(CC) $(CFLAGS) -c catsim.c -o $@

# miniaudio implementation: slow to compile, so it only rebuilds when its own
# files change. Warnings are left off because the library is not your code.
miniaudio_impl.o: miniaudio_impl.c miniaudio.h
	$(CC) -O2 -c miniaudio_impl.c -o $@

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean
