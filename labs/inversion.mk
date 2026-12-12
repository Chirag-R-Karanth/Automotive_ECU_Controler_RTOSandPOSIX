build/inversion: labs/inversion.c
	mkdir -p build
	$(CC) $(CFLAGS) -pthread $< -o $@
.PHONY: check-inversion
check-inversion: build/inversion
	$<
test: check-inversion
