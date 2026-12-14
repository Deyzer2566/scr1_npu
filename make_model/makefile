.PHONY: build

build: prog.c mnist_test_data.c
	cp prog.c ../sim/tests/neural/
	cp mnist_test_data.c ../sim/tests/neural/

prog.c: model.py compiler.py
	python3 compiler.py

model.py: model.pt convert.py
	python3 convert.py

model.pt: learn.py
	python3 learn.py

mnist_test_data.c: model.py prep_data.py
	python3 prep_data.py