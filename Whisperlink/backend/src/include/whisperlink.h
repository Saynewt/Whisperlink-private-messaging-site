/*
 *	whisperlink.h - Main header file for WhisperLink
 *	Contains function declarations, constants, and type definitions
*/

#ifndef WHISPERLINK_H // Include guard - prevents double inclusion
#define WHISPERLINK_H

// ====================
// 1. INCLUDES
// ====================

// Standard C libraries
#include <stdio.h>		// Input/output functions (printf, scanf)
#include <stdlib.h>		// Memory allocation, process control
#include <string.h>		// String manipulation functions
#include <time.h>		// Time functions
#include <ctype.h>		// Character classification functions

// Third-party libraries
#include <fcgi_stdio.h>		// FastCGI library (for web backend)
#include <sqlite3.h>		// SQLite database library
#include <jansson.h>		// JSON library (for API responses)
#include <openssl/sha.h>	// SHA hashing functions (for passwords)

// ====================
// 2. CONSTANTS
// ====================

// Application constants
#define MAX_USERNAME_LEN 50
#define MAX_PASSWORD_LEN 100
#define MAX_MESSAGE_LEN 5000
#define PROFILE_UUID_LEN 16
#define SESSION_COOKIE_NAME "whisperlink_session"

// HTTP status codes
#define HTTP_OK 200
#define HTTP_BAD_REQUEST 400
#define HTTP_UNAUTHORIZED 401
#define HTTP_NOT_FOUND 404
#define HTTP_INTERNAL_ERROR 500

// ====================
// 3. TYPE DEFINITIONS
// ================

//Structure for a user
typedef struct {
	int id;						//Database ID
	char username[MAX_USERNAME_LEN];		//Username
	char profile_uuid[PROFILE_UUID_LEN + 1];	//Unique profile link
	time_t created_at;				//Account creation time
} User;

//Structure for a message
typedef struct {
	int id;						//Database ID
	int receiver_id;				//Who receives the message
	char content[MAX_MESSAGE_LEN + 1];		//Message text
	int is_read;					//0 = unread, 1 = read
	time_t created_at;				//When message was sent
} Message;

// Structure for HTTP request context
typedef struct {
	char *method;		// pointer to GET, POST etc.
	char *path;		// pointer to Request path (/dashboard, /send/abc123)
	char *query_string;	// URL query parameters
	char *remote_addr;	// Client IP address
	char *cookie;		// HTTP cookie
} RequestContext;

// ====================
// 4. FUNCTION DECLARATIONS
// ====================

// Database functions

int init_database(void);
void close_database(void);
int create_tables(void);

// User functions
int create_user(const char *username, const char *password, char *profile_uuid);
User* get_user_by_username(const char *username);
User* get_user_by_uuid(const char *profile_uuid);
int verify_password(const char *username, const char *password);

// Message functions
int save_message(const char *profile_uuid, const char *message, const char *sender_ip);
Message* get_user_messages(int user_id, int *count);
int mark_message_as_read(int message_id, int user_id);
int get_unread_count(int user_id);

// Security functions
void generate_uuid(char *uuid, size_t len);
void hash_password(const char *password, char *output_hash);
void hash_string(const char *input, char *output_hash);
void sanitize_input(char *input, size_t max_len);
int validate_message(const char *message);

// HTTP/HTML functions
// HTTP/HTML functions
void serve_html_page(const char *title, const char *content);
void serve_homepage(FCGX_Request *request);
void serve_dashboard(FCGX_Request *request);
void serve_message_form(FCGX_Request *request, const char *profile_uuid);
void serve_404(FCGX_Request *request);
void serve_error(FCGX_Request *request, const char *message);
void handle_message_post(FCGX_Request *request, const char *profile_uuid);
void handle_register(FCGX_Request *request);
void handle_login(FCGX_Request *request);
void handle_logout(FCGX_Request *request);
void handle_api_request(FCGX_Request *request, const char *endpoint);
void serve_static_file(FCGX_Request *request, const char *path);

// Process Registration
void process_registration(FCGX_Request *request);

// Process Login
void process_login(FCGX_Request *request);

// Utility functions
char* url_decode(char *str);
char* get_current_time(void);
void log_message(const char *level, const char *message);

// ====================
// 5. GLOBAL VARIABLES (extern declarations)
// ====================

extern sqlite3 *db;  // Database connection (defined in main.c)

#endif // WHISPERLINK_H








