build/can: labs/can.c labs/trace.h
	mkdir -p build
	$(CC) $(CFLAGS) $< -o $@
.PHONY: check-can
check-can: build/can
	echo '0,30,800,90,1,NORMAL,30,0,1.0,0' | $< | grep -Fx '321#0320821E1E000100'
test: check-can
