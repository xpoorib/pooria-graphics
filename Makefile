# POORIA Graphics build.
#   make            build bin/por-pgx (pinned pooria-language + patch)
#   make test       C core tests + POORIA tests + ASan/UBSan run
#   make examples   run every example and discard the exported PNGs
#   make clean      remove build artefacts
.PHONY: all build test test-c test-asan test-por examples bench clean

all: build

build:
	./tools/build.sh

test: test-c test-asan test-por

test-c:
	gcc -std=c11 -Wall -Wextra -Werror -O1 -g tests/c/test_pgx.c native/pgx_core.c native/pgx_image.c native/pgx_canvas.c native/pgx_font.c native/pgx_shader.c native/pgx_mesh.c -lm -o /tmp/pgx_test && /tmp/pgx_test

test-asan:
	gcc -std=c11 -Wall -Wextra -Werror -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer tests/c/test_pgx.c native/pgx_core.c native/pgx_image.c native/pgx_canvas.c native/pgx_font.c native/pgx_shader.c native/pgx_mesh.c -lm -o /tmp/pgx_test_asan && ASAN_OPTIONS=detect_leaks=1 /tmp/pgx_test_asan

test-por: build
	./bin/por-pgx test

examples: build
	./bin/por-pgx run examples/vector.pooria
	./bin/por-pgx run examples/image_edit.pooria
	./bin/por-pgx run examples/data_viz.pooria
	./bin/por-pgx run examples/shader.pooria
	./bin/por-pgx run examples/render_3d.pooria
	rm -f examples/*.png

bench: build
	./bin/por-pgx run bench/bench.pooria

clean:
	rm -rf .build bin examples/*.png tests/*.ppm tests/*.png
