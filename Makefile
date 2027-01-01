.DEFAULT_GOAL := all
NAME = app
CFLAGS = -O2 -ffp-contract=off -Wall -Wextra
LDLIBS = -lraylib -lm -lcurl

all: $(NAME) verify

$(NAME): $(wildcard *.c) $(wildcard *.h)
	$(CC) $(CFLAGS) $(wildcard *.c) -o $@ $(LDLIBS)

run: all
	./$(NAME)

clean:
	rm -f $(NAME) verify

.PHONY: all run clean

.PHONY: test
test:
	$(CC) $(CFLAGS) -I. tests/scene.c effects.c assets.c collision.c scene.c lvl.c lvl_file.c platform.c modes.c obj.c player.c screen.c slope.c -o tests/scene $(LDLIBS)
	./tests/scene
	rm -f tests/scene
	$(CC) $(CFLAGS) -I. tests/slopes.c effects.c assets.c collision.c scene.c lvl.c lvl_file.c platform.c modes.c obj.c player.c screen.c slope.c -o tests/slopes $(LDLIBS)
	./tests/slopes
	rm -f tests/slopes
	$(CC) $(CFLAGS) -I. tests/orbs.c effects.c assets.c collision.c scene.c lvl.c lvl_file.c platform.c modes.c obj.c player.c screen.c slope.c -o tests/orbs $(LDLIBS)
	./tests/orbs
	rm -f tests/orbs
	$(CC) $(CFLAGS) -I. tests/extra.c effects.c assets.c collision.c scene.c lvl.c lvl_file.c platform.c modes.c obj.c player.c screen.c slope.c -o tests/extra $(LDLIBS)
	./tests/extra
	rm -f tests/extra
	$(CC) $(CFLAGS) -I. tests/update.c $(filter-out main.c game.c editor.c keys.c,$(wildcard *.c)) -o tests/update $(LDLIBS)
	@set -e; tmp=$$(mktemp -d); trap 'rm -rf "$$tmp"' EXIT; exe="$$PWD/tests/update"; cd "$$tmp"; "$$exe"
	rm -f tests/update

verify: server/verify.c $(wildcard *.h) $(wildcard *.c)
	$(CC) -O2 -ffp-contract=off -I. server/verify.c effects.c assets.c collision.c scene.c lvl.c lvl_file.c platform.c modes.c obj.c player.c screen.c slope.c startpos.c -o verify $(LDLIBS)
