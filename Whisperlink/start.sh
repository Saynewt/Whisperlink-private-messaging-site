#!/bin/bash
# WhisperLink Start Script

echo "🚀 Starting WhisperLink..."

# Get the absolute path of our project
WHISPERLINK_DIR="$(cd "$(dirname "$0")" && pwd)"
echo "📁 Project directory: $WHISPERLINK_DIR"

# Kill any existing processes
echo "🛑 Stopping any existing services..."
pkill -f whisperlink.fcgi 2>/dev/null
pkill -f "nginx.*whisperlink" 2>/dev/null

# Create necessary directories
mkdir -p "$WHISPERLINK_DIR/logs"
mkdir -p "$WHISPERLINK_DIR/data"

# Build the backend if needed
if [ ! -f "$WHISPERLINK_DIR/whisperlink.fcgi" ] || [ "$1" = "--rebuild" ]; then
    echo "🔨 Building backend..."
    cd "$WHISPERLINK_DIR"
    make clean
    make
fi

# Start the C backend
echo "🔌 Starting C backend..."
cd "$WHISPERLINK_DIR"
spawn-fcgi -s /tmp/whisperlink.sock -n ./whisperlink.fcgi &
BACKEND_PID=$!
echo "✅ Backend started (PID: $BACKEND_PID)"

# Wait a moment for backend to start
sleep 2

# Check if backend socket was created
if [ ! -S /tmp/whisperlink.sock ]; then
    echo "❌ Backend failed to create socket"
    kill $BACKEND_PID 2>/dev/null
    exit 1
fi

echo "🔌 Backend socket: /tmp/whisperlink.sock"

# Start Nginx
echo "🌐 Starting Nginx..."
cd "$WHISPERLINK_DIR"
nginx -c "$WHISPERLINK_DIR/nginx/nginx.conf" &
NGINX_PID=$!
echo "✅ Nginx started (PID: $NGINX_PID)"

# Wait for Nginx to start
sleep 3

# Check if Nginx is running
if ! ps -p $NGINX_PID > /dev/null; then
    echo "❌ Nginx failed to start. Check logs:"
    tail -n 20 /tmp/nginx_error.log 2>/dev/null || echo "No nginx error log found"
    kill $BACKEND_PID 2>/dev/null
    exit 1
fi

echo "=========================================="
echo "✅ WhisperLink is now running!"
echo "🌐 Open in browser: http://localhost:8080"
echo "🔌 Backend PID: $BACKEND_PID"
echo "🌐 Nginx PID: $NGINX_PID"
echo ""
echo "📊 To view logs:"
echo "   Backend: tail -f /tmp/nginx_access.log"
echo "   Errors:  tail -f /tmp/nginx_error.log"
echo ""
echo "🛑 To stop: ./stop.sh or kill $BACKEND_PID $NGINX_PID"
echo "=========================================="

# Save PIDs to file for stop script
echo "$BACKEND_PID $NGINX_PID" > "$WHISPERLINK_DIR/.pids"
