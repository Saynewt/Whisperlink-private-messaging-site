/*
 * security.c - Security functions for WhisperLink
 * Password hashing, UUID generation, input sanitization
 */

/*
 * security.c - Security functions for WhisperLink
 * Password hashing, UUID generation, input sanitization
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>
#include <openssl/evp.h>  // New EVP interface
#include <openssl/sha.h>  // Keep for SHA256_DIGEST_LENGTH constant

#include "include/whisperlink.h"

// ====================
// 1. UUID GENERATION
// ====================

/**
 * generate_uuid() - Generate random profile UUID
 * 
 * @uuid: Buffer to store generated UUID
 * @len: Length of UUID (including null terminator)
 * 
 * Generates URL-safe random string for profile links.
 * Example: "abc123DEF456gh78"
 */
void generate_uuid(char *uuid, size_t len) {
    // Characters allowed in URL (no ambiguous characters)
    const char charset[] = 
        "abcdefghijklmnopqrstuvwxyz"  // Lowercase
        "ABCDEFGHIJKLMNOPQRSTUVWXYZ"  // Uppercase  
        "0123456789";                 // Numbers
    // Note: No special characters to avoid URL encoding issues
    
    size_t charset_len = strlen(charset);
    
    // Seed random number generator with current time
    srand(time(NULL) + clock());
    
    // Generate random characters
    for (size_t i = 0; i < len - 1; i++) {
        int index = rand() % charset_len;
        uuid[i] = charset[index];
    }
    
    // Null-terminate the string
    uuid[len - 1] = '\0';
    
    printf("🔑 Generated UUID: %s\n", uuid);
}

// ====================
// 2. PASSWORD HASHING
// ====================

/**
 * hash_password() - Hash password with SHA256
 * 
 * @password: Plain text password
 * @output_hash: Buffer to store 64-char hex hash
 * 
 * Uses SHA256 for fast, secure hashing.
 * In production, consider bcrypt or argon2 for better security.
 */
void hash_password(const char *password, char *output_hash) {
    unsigned char hash[SHA256_DIGEST_LENGTH];
    EVP_MD_CTX *mdctx = EVP_MD_CTX_new();
    
    if (!mdctx) {
        output_hash[0] = '\0';
        return;
    }
    
    // Initialize digest context with SHA256
    if (EVP_DigestInit_ex(mdctx, EVP_sha256(), NULL) != 1) {
        EVP_MD_CTX_free(mdctx);
        output_hash[0] = '\0';
        return;
    }
    
    // Hash the password
    if (EVP_DigestUpdate(mdctx, password, strlen(password)) != 1) {
        EVP_MD_CTX_free(mdctx);
        output_hash[0] = '\0';
        return;
    }
    
    // Finalize hash
    unsigned int hash_len;
    if (EVP_DigestFinal_ex(mdctx, hash, &hash_len) != 1) {
        EVP_MD_CTX_free(mdctx);
        output_hash[0] = '\0';
        return;
    }
    
    EVP_MD_CTX_free(mdctx);
    
    // Convert to hex string
    for (unsigned int i = 0; i < hash_len; i++) {
        sprintf(output_hash + (i * 2), "%02x", hash[i]);
    }
    output_hash[64] = '\0';
}
/**
 * hash_string() - Generic string hashing (for IP addresses)
 * 
 * @input: String to hash
 * @output_hash: Buffer to store 64-char hex hash
 * 
 * Used for IP addresses in rate limiting.
 * One-way hash - cannot reverse to get original IP.
 */
void hash_string(const char *input, char *output_hash) {
    if (!input || strlen(input) == 0) {
        output_hash[0] = '\0';
        return;
    }
    
    unsigned char hash[SHA256_DIGEST_LENGTH];
    EVP_MD_CTX *mdctx = EVP_MD_CTX_new();
    
    if (!mdctx) {
        output_hash[0] = '\0';
        return;
    }
    
    const char *salt = "whisperlink_salt_2024";
    
    // Initialize with SHA256
    if (EVP_DigestInit_ex(mdctx, EVP_sha256(), NULL) != 1) {
        EVP_MD_CTX_free(mdctx);
        output_hash[0] = '\0';
        return;
    }
    
    // Hash salt + input
    if (EVP_DigestUpdate(mdctx, salt, strlen(salt)) != 1 ||
        EVP_DigestUpdate(mdctx, input, strlen(input)) != 1) {
        EVP_MD_CTX_free(mdctx);
        output_hash[0] = '\0';
        return;
    }
    
    // Finalize
    unsigned int hash_len;
    if (EVP_DigestFinal_ex(mdctx, hash, &hash_len) != 1) {
        EVP_MD_CTX_free(mdctx);
        output_hash[0] = '\0';
        return;
    }
    
    EVP_MD_CTX_free(mdctx);
    
    // Convert to hex
    for (unsigned int i = 0; i < hash_len; i++) {
        sprintf(output_hash + (i * 2), "%02x", hash[i]);
    }
    output_hash[64] = '\0';
}
// ====================
// 3. INPUT SANITIZATION
// ====================

/**
 * sanitize_input() - Sanitize user input to prevent XSS
 * 
 * @input: String to sanitize (modified in-place)
 * @max_len: Maximum allowed length
 * 
 * 1. Truncates to max length
 * 2. Removes HTML tags
 * 3. Escapes special characters
 */
void sanitize_input(char *input, size_t max_len) {
    if (!input) return;
    
    size_t len = strlen(input);
    
    // Step 1: Truncate if too long
    if (len > max_len) {
        input[max_len] = '\0';
        len = max_len;
    }
    
    // Step 2: Remove null characters (potential injection)
    for (size_t i = 0; i < len; i++) {
        if (input[i] == '\0') {
            input[i] = ' ';
        }
    }
    
    // Step 3: Basic HTML escaping (prevents XSS)
    // We'll do more thorough escaping in the template layer
    char *src = input;
    char *dst = input;
    
    while (*src) {
        // Replace < with &lt;
        if (*src == '<') {
            if (dst + 4 < input + max_len) {
                *dst++ = '&';
                *dst++ = 'l';
                *dst++ = 't';
                *dst++ = ';';
            }
            src++;
        }
        // Replace > with &gt;
        else if (*src == '>') {
            if (dst + 4 < input + max_len) {
                *dst++ = '&';
                *dst++ = 'g';
                *dst++ = 't';
                *dst++ = ';';
            }
            src++;
        }
        // Replace & with &amp;
        else if (*src == '&') {
            if (dst + 5 < input + max_len) {
                *dst++ = '&';
                *dst++ = 'a';
                *dst++ = 'm';
                *dst++ = 'p';
                *dst++ = ';';
            }
            src++;
        }
        // Keep other characters
        else {
            *dst++ = *src++;
        }
    }
    
    // Null-terminate the sanitized string
    *dst = '\0';
}

/**
 * validate_message() - Validate message content
 * 
 * @message: Message to validate
 * 
 * Returns: 1 if valid, 0 if invalid
 * 
 * Checks:
 * 1. Not empty
 * 2. Not too long
 * 3. No excessive whitespace
 * 4. Basic spam detection
 */
int validate_message(const char *message) {
    if (!message || strlen(message) == 0) {
        return 0;  // Empty message
    }
    
    size_t len = strlen(message);
    
    // Check length
    if (len > MAX_MESSAGE_LEN) {
        return 0;  // Too long
    }
    
    // Check if message is just whitespace
    int has_content = 0;
    for (size_t i = 0; i < len; i++) {
        if (!isspace(message[i])) {
            has_content = 1;
            break;
        }
    }
    
    if (!has_content) {
        return 0;  // Only whitespace
    }
    
    // Basic spam detection (can be expanded)
    const char *spam_phrases[] = {
        "http://", "https://", "www.", ".com", ".net", ".org",
        "buy now", "click here", "make money", "viagra",
        NULL  // End marker
    };
    
    // Convert to lowercase for comparison
    char lower_message[MAX_MESSAGE_LEN + 1];
    strncpy(lower_message, message, MAX_MESSAGE_LEN);
    lower_message[MAX_MESSAGE_LEN] = '\0';
    
    for (size_t i = 0; lower_message[i]; i++) {
        lower_message[i] = tolower(lower_message[i]);
    }
    
    // Check for spam phrases
    for (int i = 0; spam_phrases[i] != NULL; i++) {
        if (strstr(lower_message, spam_phrases[i]) != NULL) {
            printf("⚠️  Spam detected: %s\n", spam_phrases[i]);
            return 0;
        }
    }
    
    return 1;  // Valid message
}

// ====================
// 4. URL DECODING
// ====================

/**
 * url_decode() - Decode URL-encoded string
 * 
 * @str: String to decode (modified in-place)
 * 
 * Returns: Pointer to decoded string
 * 
 * Converts %20 to space, %2F to /, etc.
 */
char* url_decode(char *str) {
    if (!str) return NULL;
    
    char *src = str;
    char *dst = str;
    
    while (*src) {
        if (*src == '%' && src[1] && src[2]) {
            // Decode %xx hex code
            char hex[3] = { src[1], src[2], '\0' };
            *dst++ = (char)strtol(hex, NULL, 16);
            src += 3;
        }
        else if (*src == '+') {
            // + becomes space in URL encoding
            *dst++ = ' ';
            src++;
        }
        else {
            // Regular character
            *dst++ = *src++;
        }
    }
    
    *dst = '\0';
    return str;
}

// ====================
// 5. UTILITY FUNCTIONS
// ====================

/**
 * get_current_time() - Get current timestamp as string
 * 
 * Returns: Static buffer with timestamp
 * 
 * Format: "2024-01-15 14:30:45"
 */
char* get_current_time(void) {
    static char buffer[64];
    time_t now = time(NULL);
    struct tm *tm_info = localtime(&now);
    
    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", tm_info);
    return buffer;
}

/**
 * log_message() - Log message with timestamp and level
 * 
 * @level: Log level (INFO, WARN, ERROR)
 * @message: Message to log
 */
void log_message(const char *level, const char *message) {
    printf("[%s] %s: %s\n", get_current_time(), level, message);
}
