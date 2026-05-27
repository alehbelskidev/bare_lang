CC = clang
CFLAGS = -Wall -std=c99 -Icompiler/lexer

SRC_DIR = compiler
TARGET = bcc

SRCS = compiler/main.c compiler/lexer/lexer.c

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET)

clean:
	rm -f $(TARGET)
