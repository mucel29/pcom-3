# C program
CC = gcc
CCFLAGS = -Wall -Werror -std=c11 -g
LDFLAGS =
SRCS = client.c parson.c response.c request.c api.c

# Python + Flask makefile

VENV = .venv
VENV_PYTHON3 = $(VENV)/bin/python3

ADMIN ?= cosmin.asavoae:3878beae733c
PROGRAM ?= ./client

all: venv deps client

client: $(SRCS)
	$(CC) $(CFLAGS) $(SRCS) -o client $(LDFLAGS)

venv: $(VENV_PYTHON3)
$(VENV_PYTHON3):
	python3 -m venv "$(VENV)"

deps: venv
	$(VENV_PYTHON3) -m pip install -r requirements.txt

A ?= --debug --admin "$(ADMIN)"
run: client
	$(VENV_PYTHON3) checker.py $(PROGRAM) $(A)

