NAME = app
CFLAGS = -ffp-contract=off -Wall -Wextra
LDLIBS = -lraylib -lm -lcurl

$(NAME): $(wildcard *.c) $(wildcard *.h)
	$(CC) $(CFLAGS) $(wildcard *.c) -o $@ $(LDLIBS)

run: $(NAME)
	./$(NAME)

clean:
	rm -f $(NAME)

.PHONY: run clean

.PHONY: test
test:
	$(CC) $(CFLAGS) -I. tests/slopes.c effects.c assets.c collision.c lvl.c lvl_file.c modes.c obj.c player.c screen.c slope.c -o tests/slopes $(LDLIBS)
	./tests/slopes
	rm -f tests/slopes
	$(CC) $(CFLAGS) -I. tests/orbs.c effects.c assets.c collision.c lvl.c lvl_file.c modes.c obj.c player.c screen.c slope.c -o tests/orbs $(LDLIBS)
	./tests/orbs
	rm -f tests/orbs

verify: server/verify.c $(wildcard *.h) $(wildcard *.c)
	$(CC) -O2 -ffp-contract=off -I. server/verify.c effects.c assets.c collision.c lvl.c lvl_file.c modes.c obj.c player.c screen.c slope.c startpos.c -o verify $(LDLIBS)
