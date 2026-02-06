#!/bin/bash
# WhisperLink Stop Script

echo "🛑 Stopping WhisperLink..."

# Kill processes from PID file if it exists
if [ -f .pids ]; then
    echo "📄 Found PID file, stopping processes..."
    read BACKEND_PID NGINX_PID < .pids
    kill $BACKEND_PID 2>/dev/null && echo "✅ Stopped backend (PID: $BACKEND_PID)"
    kill $NGINX_PID 2>/dev/null && echo "✅ Stopped Nginx (PID: $NGINX_PID)"
    rm -f .pids
fi

# Also try to kill by name (in case PID file is missing)
pkill -f whisperlink.fcgi 2>/dev/null && echo "✅ Stopped any remaining backend processes"
pkill -f "nginx.*whisperlink" 2>/dev/null && echo "✅ Stopped any remaining Nginx processes"

# Clean up socket
rm -f /tmp/whisperlink.sock 2>/dev/null && echo "✅ Removed socket file"

echo "🎉 WhisperLink stopped"
