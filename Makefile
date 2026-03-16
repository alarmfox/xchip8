CFLAGS = -Wall -Wextra -std=c99 -Isrc/ $(shell sdl2-config --cflags)
LDFLAGS = $(shell sdl2-config --libs)

ifeq ($(DEBUG),1)
CFLAGS  += -g -O0 -DDEBUG
else
CFLAGS  += -O2
endif

SRCS := $(wildcard src/*.c)
OBJS := $(patsubst %.c,%.o,$(SRCS))
LIB_OBJS := $(filter-out src/main.o, $(OBJS))
ELF  := xchip8

# Tests
TEST_SRCS     := $(wildcard test/*.c)
TEST_BINS      = $(patsubst test/%.c,test/%,$(TEST_SRCS))

all: $(ELF)

# build main target
$(ELF): $(OBJS)
	$(CC) $(LDFLAGS) -o $@ $^

# build and run tests
test: $(TEST_BINS)
	@for t in $(TEST_BINS); do \
		echo "Running $$t..."; \
		./$$t || exit 1; \
	done

test/%: test/%.o $(LIB_OBJS)
	$(CC) $(CFLAGS) -o $@ $< $(LIB_OBJS) $(LDFLAGS)

# generic unit compilation
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(ELF) $(TEST_BINS)
