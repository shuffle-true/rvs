PYTHON ?= python3

.PHONY: all test avra clean

all:
	$(PYTHON) tools/assemble.py

test:
	$(PYTHON) tests/test_firmware.py

# Independent assembler; install AVRA separately. Run from src for includes.
avra:
	cd src && avra -o ../build/01_standard_avra.hex 01_standard.asm
	cd src && avra -o ../build/02_precision_avra.hex 02_precision.asm
	cd src && avra -o ../build/03_commands_avra.hex 03_commands.asm

clean:
	$(PYTHON) -c "from pathlib import Path; [p.unlink() for p in Path('build').glob('*') if p.is_file()]"
