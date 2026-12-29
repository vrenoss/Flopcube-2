NAME = app
CFLAGS = -Wall -Wextra
LDLIBS = -lraylib -lm

$(NAME): $(wildcard *.c) $(wildcard *.h)
	$(CC) $(CFLAGS) $(wildcard *.c) -o $@ $(LDLIBS)

run: $(NAME)
	./$(NAME)

clean:
	rm -f $(NAME)

.PHONY: run clean
