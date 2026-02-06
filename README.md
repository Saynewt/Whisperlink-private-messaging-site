1. Architecture

Client → Nginx (SSL, static files) → FastCGI C Backend → SQLite
           ↑
       Lua scripting (for simple logic)


2. Project Structure

whisperlink/
├── src/
│   ├── main.c              # FastCGI entry point
│   ├── database.c          # SQLite operations
│   ├── security.c          # Crypto & security
│   ├── utils.c             # Utilities
│   ├── handlers/
│   │   ├── auth.c          # Auth handlers
│   │   ├── messages.c      # Message handlers
│   │   └── profile.c       # Profile handlers
│   └── include/
│       └── whisperlink.h   # Headers
├── nginx/
│   ├── nginx.conf          # Main config
│   ├── lua/
│   │   └── security.lua    # Rate limiting logic
│   └── ssl/
│       ├── cert.pem
│       └── key.pem
├── static/
│   ├── css/
│   │   └── style.css
│   └── js/
│       └── copy.js
├── templates/
│   └── *.html             # HTML templates (server-side includes)
├── Makefile
├── .env
└── READme.md
