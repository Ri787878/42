NAME = codexion

CC = cc
CFLAGS = -Wall -Wextra -Werror
LDFLAGS = -pthread
RM = rm -f

SRCS = src/main.c \
       src/codexion.c \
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

OBJECTS = $(SRCS:.c=.o)

all: $(NAME)

$(NAME): $(OBJECTS)
	$(CC) $(OBJECTS) $(LDFLAGS) -o $(NAME)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	$(RM) $(OBJECTS)

fclean: clean
	$(RM) $(NAME)

re: fclean all

.PHONY: all clean fclean re
