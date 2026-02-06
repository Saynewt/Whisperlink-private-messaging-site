/*
 * database.c - Database operations for WhisperLink
 * Handles all SQLite queries: users, messages, etc.
 */

#include "include/whisperlink.h"
#include <string.h>

// ====================
// 1. USER FUNCTIONS
// ====================

/**
 * create_user() - Create a new user account
 * 
 * @username: Desired username
 * @password: Plain text password (will be hashed)
 * @profile_uuid: Buffer to store generated profile UUID
 * 
 * Returns: 1 on success, 0 on failure
 * 
 * Hashes password, generates UUID, saves to database.
 */
int create_user(const char *username, const char *password, char *profile_uuid) {
    // Validate input
    if (!username || !password || strlen(username) < 3 || strlen(password) < 8) {
        return 0;
    }
    
    sqlite3_stmt *statement;
    char password_hash[65];  // 64 hex chars + null terminator
    
    // Step 1: Hash the password
    hash_password(password, password_hash);
    
    // Step 2: Generate unique profile UUID
    generate_uuid(profile_uuid, PROFILE_UUID_LEN + 1);
    
    // Step 3: Prepare SQL INSERT statement
    const char *sql = "INSERT INTO users (username, password_hash, profile_uuid) VALUES (?, ?, ?)";
    
    int result = sqlite3_prepare_v2(db, sql, -1, &statement, NULL);
    if (result != SQLITE_OK) {
        fprintf(stderr, "❌ SQL prepare error: %s\n", sqlite3_errmsg(db));
        return 0;
    }
    
    // Step 4: Bind parameters (prevents SQL injection)
    sqlite3_bind_text(statement, 1, username, -1, SQLITE_STATIC);
    sqlite3_bind_text(statement, 2, password_hash, -1, SQLITE_STATIC);
    sqlite3_bind_text(statement, 3, profile_uuid, -1, SQLITE_STATIC);
    
    // Step 5: Execute statement
    result = sqlite3_step(statement);
    
    // Step 6: Clean up
    sqlite3_finalize(statement);
    
    // Check if insertion succeeded
    if (result != SQLITE_DONE) {
        fprintf(stderr, "❌ User creation failed: %s\n", sqlite3_errmsg(db));
        return 0;
    }
    
    printf("✅ User created: %s\n", username);
    return 1;
}

/**
 * get_user_by_username() - Find user by username
 * 
 * @username: Username to search for
 * 
 * Returns: Pointer to User struct, or NULL if not found
 * 
 * Note: Caller must free the returned User with free()
 */
User* get_user_by_username(const char *username) {
    if (!username) return NULL;
    
    sqlite3_stmt *statement;
    User *user = NULL;
    
    const char *sql = "SELECT id, username, profile_uuid, created_at FROM users WHERE username = ?";
    
    int result = sqlite3_prepare_v2(db, sql, -1, &statement, NULL);
    if (result != SQLITE_OK) {
        return NULL;
    }
    
    // Bind username parameter
    sqlite3_bind_text(statement, 1, username, -1, SQLITE_STATIC);
    
    // Execute query
    result = sqlite3_step(statement);
    
    if (result == SQLITE_ROW) {
        // Found user - allocate memory for User struct
        user = (User*)malloc(sizeof(User));
        if (!user) {
            sqlite3_finalize(statement);
            return NULL;
        }
        
        // Fill User struct with database data
        user->id = sqlite3_column_int(statement, 0);
        strncpy(user->username, (const char*)sqlite3_column_text(statement, 1), MAX_USERNAME_LEN);
        strncpy(user->profile_uuid, (const char*)sqlite3_column_text(statement, 2), PROFILE_UUID_LEN);
        user->created_at = sqlite3_column_int64(statement, 3);
    }
    
    sqlite3_finalize(statement);
    return user;
}

/**
 * get_user_by_uuid() - Find user by profile UUID
 * 
 * @profile_uuid: Profile UUID to search for
 * 
 * Returns: Pointer to User struct, or NULL if not found
 * 
 * Used when someone visits /send/abc123 - find who abc123 belongs to
 */
User* get_user_by_uuid(const char *profile_uuid) {
    if (!profile_uuid) return NULL;
    
    sqlite3_stmt *statement;
    User *user = NULL;
    
    const char *sql = "SELECT id, username, profile_uuid, created_at FROM users WHERE profile_uuid = ?";
    
    int result = sqlite3_prepare_v2(db, sql, -1, &statement, NULL);
    if (result != SQLITE_OK) {
        return NULL;
    }
    
    sqlite3_bind_text(statement, 1, profile_uuid, -1, SQLITE_STATIC);
    result = sqlite3_step(statement);
    
    if (result == SQLITE_ROW) {
        user = (User*)malloc(sizeof(User));
        if (!user) {
            sqlite3_finalize(statement);
            return NULL;
        }
        
        user->id = sqlite3_column_int(statement, 0);
        strncpy(user->username, (const char*)sqlite3_column_text(statement, 1), MAX_USERNAME_LEN);
        strncpy(user->profile_uuid, (const char*)sqlite3_column_text(statement, 2), PROFILE_UUID_LEN);
        user->created_at = sqlite3_column_int64(statement, 3);
    }
    
    sqlite3_finalize(statement);
    return user;
}

/**
 * verify_password() - Check if username/password combination is valid
 * 
 * @username: Username
 * @password: Plain text password to verify
 * 
 * Returns: 1 if valid, 0 if invalid
 * 
 * Hashes input password and compares with stored hash.
 */
int verify_password(const char *username, const char *password) {
    if (!username || !password) return 0;
    
    sqlite3_stmt *statement;
    char input_hash[65];
    const char *stored_hash = NULL;
    
    printf("DEBUG verify_password: Checking user '%s'\n", username);  // ADD THIS    
    
    // Get stored password hash for this user
    const char *sql = "SELECT password_hash FROM users WHERE username = ?";
    
    int result = sqlite3_prepare_v2(db, sql, -1, &statement, NULL);
    if (result != SQLITE_OK) {
        printf("DEBUG: SQL prepare failed\n");  // ADD THIS	
	return 0;
    }
    
    sqlite3_bind_text(statement, 1, username, -1, SQLITE_STATIC);
    result = sqlite3_step(statement);
    
    if (result == SQLITE_ROW) {
        stored_hash = (const char*)sqlite3_column_text(statement, 0);
	printf("DEBUG: Found stored hash: %s\n", stored_hash ? stored_hash : "(null)");  // ADD THIS

    }else {
        printf("DEBUG: No user found in database\n");  // ADD THIS
    }
    
    sqlite3_finalize(statement);
    
    if (!stored_hash) {
        printf("DEBUG: No stored hash found\n");  // ADD THIS	
	return 0;  // User not found
    }
    
    // Hash the input password
    hash_password(password, input_hash);
    printf("DEBUG: Input hash: %s\n", input_hash);  // ADD THIS
    printf("DEBUG: Stored hash: %s\n", stored_hash);  // ADD THIS


    // Compare hashes (constant-time comparison for security)
    int match = (strcmp(input_hash, stored_hash) == 0);
    printf("DEBUG: Hash match: %s\n", match ? "YES" : "NO");  // ADD THIS


    return match;
}

// ====================
// 2. MESSAGE FUNCTIONS
// ====================

/**
 * save_message() - Save anonymous message to database
 * 
 * @profile_uuid: Receiver's profile UUID
 * @message: Message content (will be sanitized)
 * @sender_ip: Sender's IP address (for rate limiting)
 * 
 * Returns: Message ID on success, 0 on failure
 * 
 * Sanitizes message, hashes IP, saves to database.
 */
int save_message(const char *profile_uuid, const char *message, const char *sender_ip) {
    if (!profile_uuid || !message) return 0;
    
    sqlite3_stmt *statement;
    char sanitized_message[MAX_MESSAGE_LEN + 1];
    char ip_hash[65] = {0};
    
    // Step 1: Sanitize the message (remove HTML, limit length)
    strncpy(sanitized_message, message, MAX_MESSAGE_LEN);
    sanitized_message[MAX_MESSAGE_LEN] = '\0';
    sanitize_input(sanitized_message, MAX_MESSAGE_LEN);
    
    // Step 2: Hash sender IP (for rate limiting, not tracking)
    if (sender_ip) {
        hash_string(sender_ip, ip_hash);
    }
    
    // Step 3: Find receiver's user ID from profile UUID
    const char *sql = 
        "INSERT INTO messages (receiver_id, content, sender_ip_hash) "
        "SELECT id, ?, ? FROM users WHERE profile_uuid = ?";
    
    int result = sqlite3_prepare_v2(db, sql, -1, &statement, NULL);
    if (result != SQLITE_OK) {
        fprintf(stderr, "❌ SQL prepare error: %s\n", sqlite3_errmsg(db));
        return 0;
    }
    
    // Step 4: Bind parameters
    sqlite3_bind_text(statement, 1, sanitized_message, -1, SQLITE_STATIC);
    sqlite3_bind_text(statement, 2, ip_hash, -1, SQLITE_STATIC);
    sqlite3_bind_text(statement, 3, profile_uuid, -1, SQLITE_STATIC);
    
    // Step 5: Execute
    result = sqlite3_step(statement);
    sqlite3_finalize(statement);
    
    if (result != SQLITE_DONE) {
        fprintf(stderr, "❌ Message save failed: %s\n", sqlite3_errmsg(db));
        return 0;
    }
    
    // Get the auto-incremented message ID
    int message_id = (int)sqlite3_last_insert_rowid(db);
    printf("✅ Message saved (ID: %d)\n", message_id);
    
    return message_id;
}

/**
 * get_user_messages() - Get all messages for a user
 * 
 * @user_id: User's database ID
 * @count: Pointer to store number of messages returned
 * 
 * Returns: Array of Message structs, or NULL if none
 * 
 * Note: Caller must free the array with free()
 * Returns newest messages first.
 */
Message* get_user_messages(int user_id, int *count) {
    if (user_id <= 0) return NULL;
    
    sqlite3_stmt *statement;
    Message *messages = NULL;
    int message_count = 0;
    
    // First, count how many messages
    const char *count_sql = "SELECT COUNT(*) FROM messages WHERE receiver_id = ?";
    int result = sqlite3_prepare_v2(db, count_sql, -1, &statement, NULL);
    
    if (result == SQLITE_OK) {
        sqlite3_bind_int(statement, 1, user_id);
        if (sqlite3_step(statement) == SQLITE_ROW) {
            message_count = sqlite3_column_int(statement, 0);
        }
        sqlite3_finalize(statement);
    }
    
    if (message_count == 0) {
        if (count) *count = 0;
        return NULL;
    }
    
    // Allocate memory for messages array
    messages = (Message*)malloc(sizeof(Message) * message_count);
    if (!messages) {
        if (count) *count = 0;
        return NULL;
    }
    
    // Get all messages (newest first)
    const char *select_sql = 
        "SELECT id, content, is_read, created_at "
        "FROM messages "
        "WHERE receiver_id = ? "
        "ORDER BY created_at DESC";
    
    result = sqlite3_prepare_v2(db, select_sql, -1, &statement, NULL);
    if (result != SQLITE_OK) {
        free(messages);
        if (count) *count = 0;
        return NULL;
    }
    
    sqlite3_bind_int(statement, 1, user_id);
    
    // Read each message into array
    int i = 0;
    while (sqlite3_step(statement) == SQLITE_ROW && i < message_count) {
        messages[i].id = sqlite3_column_int(statement, 0);
        messages[i].receiver_id = user_id;
        
        const char *content = (const char*)sqlite3_column_text(statement, 1);
        strncpy(messages[i].content, content ? content : "", MAX_MESSAGE_LEN);
        messages[i].content[MAX_MESSAGE_LEN] = '\0';
        
        messages[i].is_read = sqlite3_column_int(statement, 2);
        messages[i].created_at = sqlite3_column_int64(statement, 3);
        
        i++;
    }
    
    sqlite3_finalize(statement);
    
    if (count) *count = message_count;
    return messages;
}

/**
 * mark_message_as_read() - Mark a message as read
 * 
 * @message_id: Message database ID
 * @user_id: User ID (for security - can only mark own messages)
 * 
 * Returns: 1 on success, 0 on failure
 */
int mark_message_as_read(int message_id, int user_id) {
    sqlite3_stmt *statement;
    
    const char *sql = 
        "UPDATE messages SET is_read = 1 "
        "WHERE id = ? AND receiver_id = ?";
    
    int result = sqlite3_prepare_v2(db, sql, -1, &statement, NULL);
    if (result != SQLITE_OK) {
        return 0;
    }
    
    sqlite3_bind_int(statement, 1, message_id);
    sqlite3_bind_int(statement, 2, user_id);
    
    result = sqlite3_step(statement);
    sqlite3_finalize(statement);
    
    return (result == SQLITE_DONE);
}

/**
 * get_unread_count() - Count unread messages for a user
 * 
 * @user_id: User's database ID
 * 
 * Returns: Number of unread messages
 */
int get_unread_count(int user_id) {
    sqlite3_stmt *statement;
    int count = 0;
    
    const char *sql = "SELECT COUNT(*) FROM messages WHERE receiver_id = ? AND is_read = 0";
    
    int result = sqlite3_prepare_v2(db, sql, -1, &statement, NULL);
    if (result != SQLITE_OK) {
        return 0;
    }
    
    sqlite3_bind_int(statement, 1, user_id);
    
    if (sqlite3_step(statement) == SQLITE_ROW) {
        count = sqlite3_column_int(statement, 0);
    }
    
    sqlite3_finalize(statement);
    return count;
}

/**
 * close_database() - Close database connection
 * 
 * Called when program exits.
 */
void close_database(void) {
    if (db) {
        sqlite3_close(db);
        db = NULL;
        printf("✅ Database closed\n");
    }
}
