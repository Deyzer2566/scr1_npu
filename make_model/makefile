.PHONY: build

build: prog.c mnist_test_data.c
	cp prog.c ../sim/tests/neural/
	cp mnist_test_data.c ../sim/tests/neural/

prog.c: model.py
	python compiler.py

model.py: model.pt
	python learn.py

mnist_test_data.c: model.py
	python prep_data.py