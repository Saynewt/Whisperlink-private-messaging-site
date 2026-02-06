/*
 * main.c - Entry point for WhisperLink FastCGI backend
 * This is where the program starts and runs the main loop
 */

// Include our header file with declarations
#include "include/whisperlink.h"

// ====================
// GLOBAL VARIABLES
// ====================

// Database connection - shared across all functions
sqlite3 *db = NULL;

// ====================
// 1. DATABASE INITIALIZATION
// ====================

/**
 * init_database() - Initialize SQLite database connection
 * 
 * Returns: 1 on success, 0 on failure
 * 
 * Opens the database file and creates tables if they don't exist.
 * Called once when the program starts.
 */
int init_database(void) {
    int result;
    
    // Open database file (creates it if doesn't exist)
    result = sqlite3_open("whisperlink.db", &db);
    if (result != SQLITE_OK) {
        // Print error to server logs (not to user!)
        fprintf(stderr, "❌ Database error: %s\n", sqlite3_errmsg(db));
        return 0;  // Failure
    }
    
    printf("✅ Database opened successfully\n");
    
    // Create tables if they don't exist
    return create_tables();
}

/**
 * create_tables() - Create database tables
 * 
 * Creates users and messages tables with proper indexes.
 * Uses SQLite's "IF NOT EXISTS" to avoid errors on restart.
 */
int create_tables(void) {
    // SQL statement to create users table
    const char *users_sql = 
        "CREATE TABLE IF NOT EXISTS users ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "username TEXT UNIQUE NOT NULL,"
        "password_hash TEXT NOT NULL,"
        "profile_uuid TEXT UNIQUE NOT NULL,"
        "created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP"
        ");";
    
    // SQL statement to create messages table
    const char *messages_sql = 
        "CREATE TABLE IF NOT EXISTS messages ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "receiver_id INTEGER NOT NULL,"
        "content TEXT NOT NULL,"
        "sender_ip_hash TEXT,"
        "is_read BOOLEAN DEFAULT 0,"
        "created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,"
        "FOREIGN KEY(receiver_id) REFERENCES users(id)"
        ");";
    
    // SQL statements to create indexes (makes queries faster)
    const char *indexes_sql[] = {
        "CREATE INDEX IF NOT EXISTS idx_profile_uuid ON users(profile_uuid);",
        "CREATE INDEX IF NOT EXISTS idx_receiver_id ON messages(receiver_id);",
        "CREATE INDEX IF NOT EXISTS idx_created_at ON messages(created_at DESC);",
        NULL  // Marks end of array
    };
    
    char *error_message = NULL;
    int result;
    
    // Execute users table creation
    result = sqlite3_exec(db, users_sql, NULL, NULL, &error_message);
    if (result != SQLITE_OK) {
        fprintf(stderr, "❌ Users table error: %s\n", error_message);
        sqlite3_free(error_message);
        return 0;
    }
    
    // Execute messages table creation
    result = sqlite3_exec(db, messages_sql, NULL, NULL, &error_message);
    if (result != SQLITE_OK) {
        fprintf(stderr, "❌ Messages table error: %s\n", error_message);
        sqlite3_free(error_message);
        return 0;
    }
    
    // Create all indexes
    for (int i = 0; indexes_sql[i] != NULL; i++) {
        result = sqlite3_exec(db, indexes_sql[i], NULL, NULL, &error_message);
        if (result != SQLITE_OK) {
            fprintf(stderr, "❌ Index error: %s\n", error_message);
            sqlite3_free(error_message);
            // Continue anyway - indexes are optional
        }
    }
    
    printf("✅ Database tables created/verified\n");
    return 1;  // Success
}

// ====================
// 2. REQUEST HANDLER
// ====================

/**
 * handle_request() - Route HTTP requests to appropriate handlers
 * 
 * @request: FastCGI request object containing HTTP data
 * 
 * This is like a traffic director - looks at the URL path
 * and sends the request to the right function.
 */
void handle_request(FCGX_Request *request) {
    // Get the request path (URL without domain)
    const char *path = FCGX_GetParam("REQUEST_URI", request->envp);
    const char *method = FCGX_GetParam("REQUEST_METHOD", request->envp);
    
    // Set default HTTP headers for HTML response
    FCGX_FPrintF(request->out, "Content-Type: text/html\r\n\r\n");

    // Log the request (for debugging)
    printf("📨 Request: %s %s\n", method, path);
    
    // Route based on URL path
    if (strcmp(path, "/") == 0) {
        // Home page
        serve_homepage(request);
    }
    else if (strcmp(path, "/dashboard") == 0) {
        // User dashboard (needs authentication)
        serve_dashboard(request);
    }
    else if (strncmp(path, "/send/", 6) == 0) {
        // Send message page - /send/abc123
        if (strcmp(method, "GET") == 0) {
            // Show message form
            serve_message_form(request, path + 6);  // Skip "/send/"
        }
        else if (strcmp(method, "POST") == 0) {
            // Process message submission
            handle_message_post(request, path + 6);
        }
        else {
            serve_404(request);  // Invalid method
        }
    }
    else if (strcmp(path, "/register") == 0) {
        // User registration
        handle_register(request);
    }
    else if (strcmp(path, "/login") == 0) {
        // User login
        handle_login(request);
    }
    else if (strcmp(path, "/logout") == 0) {
        // User logout
        handle_logout(request);
    }
    else if (strncmp(path, "/api/", 5) == 0) {
        // API endpoints (for future AJAX calls)
        handle_api_request(request, path + 5);
    }
    else if (strncmp(path, "/static/", 8) == 0) {
        // Static files should be served by Nginx, but fallback
        serve_static_file(request, path);
    }
    else {
        // 404 - Page not found
        serve_404(request);
    }
    
    // End HTTP response
    FCGX_FPrintF(request->out, "\r\n");
}

// ====================
// 3. MAIN FUNCTION
// ====================

/**
 * main() - Entry point of the program
 * 
 * This function:
 * 1. Initializes everything
 * 2. Enters infinite loop to handle requests
 * 3. Cleans up on exit
 * 
 * Returns: 0 on success, 1 on error
 */
int main(void) {
    printf("🚀 WHISPERLINK BACKEND STARTING - DEBUG TEST\n");
    fflush(stdout);
    printf("🚀 Starting WhisperLink backend...\n");
    
    // Step 1: Initialize database
    if (!init_database()) {
        fprintf(stderr, "❌ Failed to initialize database\n");
        return 1;
    }
    
    // Step 2: Initialize FastCGI library
    FCGX_Init();
    
    // Step 3: Create Unix socket for Nginx to connect to
    int socket_fd = FCGX_OpenSocket("/tmp/whisperlink.sock", 100);
    if (socket_fd < 0) {
        fprintf(stderr, "❌ Failed to create socket\n");
        sqlite3_close(db);
        return 1;
    }
    
    printf("✅ Listening on /tmp/whisperlink.sock\n");
    
    // Step 4: Set up request object
    FCGX_Request request;
    FCGX_InitRequest(&request, socket_fd, 0);
    
    // Step 5: MAIN LOOP - Handle requests forever
    printf("✅ Ready to accept requests\n");
    printf("👉 Try: http://localhost\n");
    
    while (FCGX_Accept_r(&request) >= 0) {
        // Handle each incoming request
        handle_request(&request);
        
        // Finish this request
        FCGX_Finish_r(&request);
    }
    
    // Step 6: Cleanup (this only runs if loop ends)
    printf("🛑 Shutting down...\n");
    sqlite3_close(db);
    
    return 0;
}
