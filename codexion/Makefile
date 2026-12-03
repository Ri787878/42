NAME = codexion.a

CC = cc
CFLAGS = -Wall -Wextra -Werror
LDLIBS = -lpthread
AR = ar rcs
RM = rm -f

CORE_SRCS =	src/codexion.c \
		src/parcer/parcer.c \
		src/utils/utils_debug.c \
		src/utils/utils_declare.c \
		src/utils/utils_time.c \
		src/threads/monitor_thread.c \
		src/threads/coder_scheduler.c \
		src/threads/coder_acquire.c \
		src/threads/coder_finish.c \
		src/threads/coder_wait.c \
		src/threads/coder_thread.c

SRCS = src/main.c $(CORE_SRCS)

TEST_SRCS = tester/tester.c $(CORE_SRCS)

OBJECTS = $(SRCS:.c=.o)
TEST_OBJECTS = $(TEST_SRCS:.c=.o)

all: $(NAME)

$(OBJECTS) $(TEST_OBJECTS): src/codexion.h

$(NAME): $(OBJECTS)
	$(AR) $(NAME) $(OBJECTS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

tester: $(TEST_OBJECTS)
	$(CC) -w -o tester_exec $(TEST_OBJECTS) $(LDLIBS)

codexion: $(SRCS)
	$(CC) $(CFLAGS) -o $@ $(SRCS) $(LDLIBS)

test: tester cli-test
	./tester_exec

cli-test: codexion
	sh tester/test_cli.sh

valgrind-test: codexion
	sh tester/test_cli.sh valgrind

run: codexion
	./codexion

clean:
	$(RM) $(OBJECTS) $(TEST_OBJECTS)

fclean: clean
	$(RM) $(NAME) tester_exec codexion

re: fclean all

.PHONY: all clean fclean re codexion run tester test cli-test valgrind-test

