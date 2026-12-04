# Makefile for 3dcube

# Compiler and flags
CC = gcc
CFLAGS = -Wall -O2
LDFLAGS = -lm

# Target executable name
TARGET = 3dcube

# Source files
SRC = main.c

# Installation directory
PREFIX = /usr/local
BINDIR = $(PREFIX)/bin

# Default target
all: $(TARGET)

# Build the executable
$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $(SRC) $(LDFLAGS) -o $(TARGET)

# Install the executable
install: $(TARGET)
	install -d $(BINDIR)
	install -m 755 $(TARGET) $(BINDIR)/$(TARGET)
	@echo "Installed $(TARGET) to $(BINDIR)"

# Uninstall the executable
uninstall:
	rm -f $(BINDIR)/$(TARGET)
	@echo "Uninstalled $(TARGET) from $(BINDIR)"

# Clean build artifacts
clean:
	rm -f $(TARGET)

# Phony targets
.PHONY: all install uninstall clean
