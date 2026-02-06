# WhisperLink Makefile
# This file defines how to compile the C backend

# ====================
# 1. VARIABLES (Settings)
# ====================

# CC: C compiler to use (gcc)
CC = gcc

# CFLAGS: Compiler flags (options for gcc)
CFLAGS = -Wall -Wextra -O2 -g
# -Wall: Enable all common warnings
# -Wextra: Enable extra warnings
# -O2: Optimization level 2 (balanced speed/size)
# -g: Include debugging information

# LDFLAGS: Linker flags (libraries to link with)
LDFLAGS = -lfcgi -lsqlite3 -ljansson -lcrypto
# -lfcgi: FastCGI library (for web backend)
# -lsqlite3: SQLite database library
# -ljansson: JSON library (for API responses)
# -lcrypto: OpenSSL crypto library (for hashing passwords)

# INCLUDE: Where to find header files (.h files)
INCLUDE = -I./backend/src/include -I/usr/include

# SOURCES: All C source files
SOURCES = backend/src/main.c \
          backend/src/api.c \
          backend/src/database.c \
          backend/src/security.c

# OBJECTS: Compiled object files (.o files)
OBJECTS = $(SOURCES:.c=.o)
# This converts main.c -> main.o, api.c -> api.o, etc.

# TARGET: The final executable name
TARGET = whisperlink.fcgi

# ====================
# 2. TARGETS (Build Rules)
# ====================

# Default target: when you type "make" without arguments
all: $(TARGET)

# Rule to build the final executable
# $(TARGET): whisperlink.fcgi depends on all object files
$(TARGET): $(OBJECTS)
	# Link object files into final executable
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)
	# $@ = target name (whisperlink.fcgi)
	# $^ = all dependencies (all .o files)
	@echo "✅ Build successful: $(TARGET)"

# Rule to compile C files into object files
# Pattern rule: any .c file -> .o file
%.o: %.c
	# Compile C file to object file
	$(CC) $(CFLAGS) $(INCLUDE) -c $< -o $@
	# $< = first dependency (the .c file)
	# $@ = target (the .o file)

# ====================
# 3. UTILITY TARGETS
# ====================

# Clean: remove compiled files
clean:
	# Remove object files and executable
	rm -f $(OBJECTS) $(TARGET)
	@echo "🧹 Cleaned build files"

# Run: start the backend
run: $(TARGET)
	# Start FastCGI process with socket
	spawn-fcgi -s /tmp/whisperlink.sock -n ./$(TARGET)
	@echo "🚀 Backend running on /tmp/whisperlink.sock"

# Install: copy to system directory (for production)
install: $(TARGET)
	cp $(TARGET) /usr/local/bin/
	@echo "📦 Installed to /usr/local/bin/"

# Test: run a simple test
test:
	@echo "🧪 Running tests..."
	# We'll add tests later

# Help: show available commands
help:
	@echo "Available commands:"
	@echo "  make all     - Build the backend (default)"
	@echo "  make clean   - Remove compiled files"
	@echo "  make run     - Start the backend"
	@echo "  make install - Install to system"
	@echo "  make test    - Run tests"
	@echo "  make help    - Show this help"

# ====================
# 4. PHONY TARGETS
# ====================

# These are "phony" targets (not actual files)
.PHONY: all clean run install test help
