.PHONY: app build clean flash run

app:
	python3 ./make.py

build:
	goil --templates=/home/theo/E5e/RTOS/trampoline/goil/templates --target=cortex-m/armv7em/stm32f407/stm32f4discovery main.oil

clean:
	rm -f *.o *.d *.elf *.bin *.py *.map
	rm -rf build

flash:
	st-flash write main_exe.bin 0x8000000
	st-flash reset

gdb:
	gdb-multiarch main_exe

run: build app flash

