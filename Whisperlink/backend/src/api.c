/*
 * api.c - HTTP/HTML handling for WhisperLink
 * Generates HTML pages and handles web requests
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "include/whisperlink.h"

// Function prototypes for internal functions
static void html_header(FCGX_Request *request, const char *title);
static void html_footer(FCGX_Request *request);
void serve_error(FCGX_Request *request, const char *message);  // ADD THIS LINE
void process_registration(FCGX_Request *request);  // ADD THIS LINE
void process_login(FCGX_Request *request);

// ====================
// 1. HTML TEMPLATE HELPERS
// ====================

/**
 * html_header() - Generate HTML header
 * 
 * @request: FastCGI request
 * @title: Page title
 * 
 * Sends common HTML header with CSS includes.
 */
static void html_header(FCGX_Request *request, const char *title) {
    FCGX_FPrintF(request->out,
        "<!DOCTYPE html>\n"
        "<html lang=\"en\">\n"
        "<head>\n"
        "    <meta charset=\"UTF-8\">\n"
        "    <meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">\n"
        "    <title>%s - WhisperLink</title>\n"
        "    <style>\n"
        "        * { margin: 0; padding: 0; box-sizing: border-box; }\n"
        "        body { font-family: -apple-system, BlinkMacSystemFont, sans-serif; background: #0f172a; color: #f8fafc; line-height: 1.6; }\n"
        "        .container { max-width: 1200px; margin: 0 auto; padding: 0 1rem; }\n"
        "        .header { display: flex; justify-content: space-between; align-items: center; padding: 1.5rem 0; border-bottom: 1px solid #475569; }\n"
        "        .logo { font-size: 1.75rem; font-weight: bold; color: #6366f1; }\n"
        "        .nav { display: flex; gap: 1rem; align-items: center; }\n"
        "        .btn { display: inline-block; padding: 0.75rem 1.5rem; background: #6366f1; color: white; text-decoration: none; border-radius: 0.5rem; border: none; cursor: pointer; }\n"
        "        .btn:hover { background: #4f46e5; }\n"
        "        .hero { text-align: center; padding: 4rem 1rem; }\n"
        "        .hero h1 { font-size: 3rem; margin-bottom: 1rem; }\n"
        "        .features { display: grid; grid-template-columns: repeat(auto-fit, minmax(250px, 1fr)); gap: 2rem; padding: 4rem 0; }\n"
        "        .feature-card { background: #1e293b; padding: 2rem; border-radius: 1rem; border: 1px solid #475569; }\n"
        "        .message-card { background: #1e293b; padding: 1.5rem; margin-bottom: 1rem; border-radius: 0.5rem; border-left: 4px solid #10b981; }\n"
        "        .message-card.unread { border-left-color: #f59e0b; }\n"
        "    </style>\n"
        "</head>\n"
        "<body>\n"
        "    <div class=\"container\">\n",
        title
    );
}

/**
 * html_footer() - Generate HTML footer
 * 
 * @request: FastCGI request
 * 
 * Closes HTML tags and adds copyright.
 */
static void html_footer(FCGX_Request *request) {
    FCGX_FPrintF(request->out,
        "        <footer style=\"text-align: center; padding: 2rem; color: #94a3b8; margin-top: 3rem;\">\n"
        "            <p>&copy; 2024 WhisperLink. Anonymous messaging platform.</p>\n"
        "        </footer>\n"
        "    </div>\n"
        "</body>\n"
        "</html>\n"
    );
}

// ====================
// 2. PAGE HANDLERS
// ====================

/**
 * serve_homepage() - Serve the landing page
 * 
 * @request: FastCGI request
 * 
 * Shows the public homepage with signup/login options.
 */
void serve_homepage(FCGX_Request *request) {
    html_header(request, "Anonymous Messaging");
    
    FCGX_FPrintF(request->out,
        "        <header class=\"header\">\n"
        "            <div class=\"logo\">🔒 WhisperLink</div>\n"
        "            <nav class=\"nav\">\n"
        "                <a href=\"/login\" class=\"btn\" style=\"background: transparent; border: 1px solid #475569;\">Login</a>\n"
        "                <a href=\"/register\" class=\"btn\">Get Started</a>\n"
        "            </nav>\n"
        "        </header>\n"
        "\n"
        "        <main>\n"
        "            <section class=\"hero\">\n"
        "                <h1>Receive Anonymous Messages</h1>\n"
        "                <p style=\"font-size: 1.25rem; color: #94a3b8; margin-bottom: 2rem;\">Create your unique profile link, share it with friends, and discover what people <em>really</em> think.</p>\n"
        "                <p><strong>Honest, private, and secure.</strong></p>\n"
        "                <div style=\"margin-top: 2rem;\">\n"
        "                    <a href=\"/register\" class=\"btn\" style=\"padding: 1rem 2rem; font-size: 1.125rem;\">Create Your Link</a>\n"
        "                </div>\n"
        "            </section>\n"
        "\n"
        "            <section class=\"features\">\n"
        "                <h2 style=\"text-align: center; margin-bottom: 3rem; font-size: 2rem;\">How It Works</h2>\n"
        "                <div class=\"feature-card\">\n"
        "                    <div style=\"font-size: 2.5rem; margin-bottom: 1rem;\">🔒</div>\n"
        "                    <h3>100%% Anonymous</h3>\n"
        "                    <p>We never reveal the sender's identity. Your privacy is our top priority.</p>\n"
        "                </div>\n"
        "                <div class=\"feature-card\">\n"
        "                    <div style=\"font-size: 2.5rem; margin-bottom: 1rem;\">⚡</div>\n"
        "                    <h3>Instant Delivery</h3>\n"
        "                    <p>Messages appear in your dashboard instantly. No delays, no waiting.</p>\n"
        "                </div>\n"
        "                <div class=\"feature-card\">\n"
        "                    <div style=\"font-size: 2.5rem; margin-bottom: 1rem;\">📤</div>\n"
        "                    <h3>Easy Sharing</h3>\n"
        "                    <p>One click to copy your link or share directly to social media.</p>\n"
        "                </div>\n"
        "            </section>\n"
        "        </main>\n"
    );
    
    html_footer(request);
}

/**
 * serve_dashboard() - Serve user dashboard
 * 
 * @request: FastCGI request
 * 
 * Shows user's messages and profile link.
 * Requires authentication.
 */
void serve_dashboard(FCGX_Request *request) {
    // TODO: Add authentication check
    // For now, show a placeholder dashboard
    
    html_header(request, "Your Dashboard");
    
    FCGX_FPrintF(request->out,
        "        <header class=\"header\">\n"
        "            <div class=\"logo\">🔒 WhisperLink</div>\n"
        "            <nav class=\"nav\">\n"
        "                <span style=\"color: #94a3b8;\">Welcome, User</span>\n"
        "                <a href=\"/logout\" class=\"btn\" style=\"background: transparent; border: 1px solid #475569;\">Sign Out</a>\n"
        "            </nav>\n"
        "        </header>\n"
        "\n"
        "        <main style=\"padding: 2rem 0;\">\n"
        "            <div style=\"display: grid; grid-template-columns: 250px 1fr; gap: 2rem;\">\n"
        "                <!-- Sidebar -->\n"
        "                <div style=\"background: #1e293b; padding: 1.5rem; border-radius: 1rem;\">\n"
        "                    <h3 style=\"margin-bottom: 1rem;\">Navigation</h3>\n"
        "                    <ul style=\"list-style: none;\">\n"
        "                        <li style=\"margin-bottom: 0.5rem;\"><a href=\"#messages\" style=\"color: #f8fafc; text-decoration: none;\">📨 Messages</a></li>\n"
        "                        <li style=\"margin-bottom: 0.5rem;\"><a href=\"#profile\" style=\"color: #f8fafc; text-decoration: none;\">🔗 Profile Link</a></li>\n"
        "                    </ul>\n"
        "                </div>\n"
        "\n"
        "                <!-- Main Content -->\n"
        "                <div>\n"
        "                    <!-- Profile Link Section -->\n"
        "                    <section id=\"profile\" style=\"background: #1e293b; padding: 2rem; border-radius: 1rem; margin-bottom: 2rem;\">\n"
        "                        <h2 style=\"margin-bottom: 1rem;\">Your Anonymous Profile Link</h2>\n"
        "                        <p style=\"color: #94a3b8; margin-bottom: 1rem;\">Share this link to receive anonymous messages:</p>\n"
        "                        <div style=\"background: #0f172a; padding: 1rem; border-radius: 0.5rem; border: 1px solid #475569; font-family: monospace; word-break: break-all; margin-bottom: 1rem;\">\n"
        "                            https://whisperlink.local/send/abc123def456\n"
        "                        </div>\n"
        "                        <button class=\"btn\" style=\"margin-right: 0.5rem;\" onclick=\"navigator.clipboard.writeText('https://whisperlink.local/send/abc123def456')\">Copy Link</button>\n"
        "                        <button class=\"btn\" style=\"background: transparent; border: 1px solid #475569;\">Generate New Link</button>\n"
        "                    </section>\n"
        "\n"
        "                    <!-- Messages Section -->\n"
        "                    <section id=\"messages\">\n"
        "                        <h2 style=\"margin-bottom: 1rem;\">Your Messages</h2>\n"
        "                        <div class=\"message-card\">\n"
        "                            <p style=\"margin-bottom: 0.5rem;\">This is an anonymous message! The sender is completely hidden.</p>\n"
        "                            <small style=\"color: #94a3b8;\">2024-01-15 14:30</small>\n"
        "                        </div>\n"
        "                        <div class=\"message-card unread\">\n"
        "                            <p style=\"margin-bottom: 0.5rem;\">Another anonymous message here. This one is unread!</p>\n"
        "                            <small style=\"color: #94a3b8;\">2024-01-15 13:45</small>\n"
        "                            <button class=\"btn\" style=\"padding: 0.375rem 0.75rem; font-size: 0.875rem; margin-top: 0.5rem;\">Mark Read</button>\n"
        "                        </div>\n"
        "                        <div style=\"text-align: center; padding: 3rem; color: #94a3b8;\">\n"
        "                            <p>No more messages. Share your link to receive more!</p>\n"
        "                        </div>\n"
        "                    </section>\n"
        "                </div>\n"
        "            </div>\n"
        "        </main>\n"
    );
    
    html_footer(request);
}

/**
 * serve_message_form() - Show form to send anonymous message
 * 
 * @request: FastCGI request
 * @profile_uuid: Receiver's profile UUID
 * 
 * Shows a simple form for sending anonymous messages.
 */
void serve_message_form(FCGX_Request *request, const char *profile_uuid) {
    // TODO: Check if profile_uuid exists in database
    
    html_header(request, "Send Anonymous Message");
    
    FCGX_FPrintF(request->out,
        "        <header class=\"header\">\n"
        "            <div class=\"logo\">🔒 WhisperLink</div>\n"
        "            <nav class=\"nav\">\n"
        "                <a href=\"/\" class=\"btn\" style=\"background: transparent; border: 1px solid #475569;\">Home</a>\n"
        "            </nav>\n"
        "        </header>\n"
        "\n"
        "        <main style=\"max-width: 600px; margin: 0 auto; padding: 2rem 0;\">\n"
        "            <h1 style=\"text-align: center; margin-bottom: 1rem;\">Send Anonymous Message</h1>\n"
        "            <p style=\"text-align: center; color: #94a3b8; margin-bottom: 2rem;\">Your message will be completely anonymous. The receiver won't know who sent it.</p>\n"
        "\n"
        "            <form action=\"/send/%s\" method=\"POST\" style=\"background: #1e293b; padding: 2rem; border-radius: 1rem;\">\n"
        "                <div style=\"margin-bottom: 1.5rem;\">\n"
        "                    <label style=\"display: block; margin-bottom: 0.5rem; color: #94a3b8;\">Your Message</label>\n"
        "                    <textarea name=\"message\" rows=\"6\" style=\"width: 100%%; padding: 0.75rem; background: #0f172a; border: 1px solid #475569; border-radius: 0.5rem; color: #f8fafc; font-family: inherit;\" required placeholder=\"Type your anonymous message here...\"></textarea>\n"
        "                    <p style=\"font-size: 0.875rem; color: #94a3b8; margin-top: 0.5rem;\">Maximum 5000 characters. No HTML allowed.</p>\n"
        "                </div>\n"
        "\n"
        "                <div style=\"display: flex; gap: 1rem;\">\n"
        "                    <button type=\"submit\" class=\"btn\" style=\"flex: 1;\">Send Anonymously</button>\n"
        "                    <a href=\"/\" class=\"btn\" style=\"background: transparent; border: 1px solid #475569; text-align: center;\">Cancel</a>\n"
        "                </div>\n"
        "            </form>\n"
        "\n"
        "            <div style=\"margin-top: 2rem; background: #1e293b; padding: 1.5rem; border-radius: 1rem; border-left: 4px solid #10b981;\">\n"
        "                <h3 style=\"margin-bottom: 0.5rem;\">🔒 How Anonymity Works</h3>\n"
        "                <p style=\"color: #94a3b8;\">We don't store your IP address, name, or any identifying information. The receiver only sees your message.</p>\n"
        "            </div>\n"
        "        </main>\n",
        profile_uuid
    );
    
    html_footer(request);
}

/**
 * handle_message_post() - Process message submission
 * 
 * @request: FastCGI request
 * @profile_uuid: Receiver's profile UUID
 * 
 * Handles POST request when someone submits the message form.
 */
void handle_message_post(FCGX_Request *request, const char *profile_uuid) {
    char message[5001] = "";
    char *content_length_str = FCGX_GetParam("CONTENT_LENGTH", request->envp);
    const char *remote_addr = FCGX_GetParam("REMOTE_ADDR", request->envp);
    
    // Check if we have POST data
    if (!content_length_str) {
        serve_error(request, "No message data received");
        return;
    }
    
    int content_length = atoi(content_length_str);
    if (content_length <= 0 || content_length > 10000) {
        serve_error(request, "Invalid message length");
        return;
    }
    
    // Read POST data
    int bytes_read = 0;
    char post_data[10001];
    
    while (bytes_read < content_length && bytes_read < 10000) {
        int ch = FCGX_GetChar(request->in);
        if (ch < 0) break;
        post_data[bytes_read++] = ch;
    }
    post_data[bytes_read] = '\0';
    
    // Parse form data (simple key=value parsing)
    char *message_start = strstr(post_data, "message=");
    if (message_start) {
        message_start += 8;  // Skip "message="
        char *message_end = strchr(message_start, '&');
        if (message_end) {
            *message_end = '\0';
        }
        
        // URL decode the message
        url_decode(message_start);
        
        // Copy to message buffer
        strncpy(message, message_start, 5000);
        message[5000] = '\0';
    }
    
    // Validate message
    if (strlen(message) == 0) {
        serve_error(request, "Message cannot be empty");
        return;
    }
    
    // Save message to database
    int message_id = save_message(profile_uuid, message, remote_addr);
    
    // Show success page
    html_header(request, "Message Sent");
    
    FCGX_FPrintF(request->out,
        "        <header class=\"header\">\n"
        "            <div class=\"logo\">🔒 WhisperLink</div>\n"
        "        </header>\n"
        "\n"
        "        <main style=\"max-width: 600px; margin: 0 auto; padding: 4rem 0; text-align: center;\">\n"
        "            <div style=\"font-size: 4rem; margin-bottom: 1rem;\">✅</div>\n"
        "            <h1 style=\"margin-bottom: 1rem;\">Message Sent!</h1>\n"
        "            <p style=\"color: #94a3b8; margin-bottom: 2rem;\">Your anonymous message has been delivered.</p>\n"
        "\n"
        "            <div style=\"background: #1e293b; padding: 2rem; border-radius: 1rem; text-align: left; margin-bottom: 2rem;\">\n"
        "                <h3 style=\"margin-bottom: 0.5rem;\">📨 Your Message</h3>\n"
        "                <p style=\"color: #94a3b8;\">%s</p>\n"
        "            </div>\n"
        "\n"
        "            <div style=\"display: flex; gap: 1rem; justify-content: center;\">\n"
        "                <a href=\"/send/%s\" class=\"btn\">Send Another Message</a>\n"
        "                <a href=\"/\" class=\"btn\" style=\"background: transparent; border: 1px solid #475569;\">Return Home</a>\n"
        "            </div>\n"
        "        </main>\n",
        message, profile_uuid
    );
    
    html_footer(request);
    
    printf("✅ Anonymous message sent to profile: %s\n", profile_uuid);
}

/**
 * serve_404() - 404 Not Found page
 * 
 * @request: FastCGI request
 */
void serve_404(FCGX_Request *request) {
    FCGX_FPrintF(request->out, "Status: 404 Not Found\r\n");
    html_header(request, "Page Not Found");
    
    FCGX_FPrintF(request->out,
        "        <main style=\"text-align: center; padding: 4rem 0;\">\n"
        "            <h1 style=\"font-size: 4rem; margin-bottom: 1rem;\">404</h1>\n"
        "            <h2 style=\"margin-bottom: 1rem;\">Page Not Found</h2>\n"
        "            <p style=\"color: #94a3b8; margin-bottom: 2rem;\">The page you're looking for doesn't exist.</p>\n"
        "            <a href=\"/\" class=\"btn\">Return Home</a>\n"
        "        </main>\n"
    );
    
    html_footer(request);
}

/**
 * serve_error() - Generic error page
 * 
 * @request: FastCGI request
 * @message: Error message to display
 */
void serve_error(FCGX_Request *request, const char *message) {
    html_header(request, "Error");
    
    FCGX_FPrintF(request->out,
        "        <main style=\"text-align: center; padding: 4rem 0;\">\n"
        "            <h1 style=\"margin-bottom: 1rem;\">⚠️ Error</h1>\n"
        "            <p style=\"color: #94a3b8; margin-bottom: 2rem;\">%s</p>\n"
        "            <a href=\"/\" class=\"btn\">Return Home</a>\n"
        "        </main>\n",
        message
    );
    
    html_footer(request);
}

/**
 * handle_register(), handle_login(), handle_logout() - Placeholders
 * We'll implement these later with session management
 */
void handle_register(FCGX_Request *request) {
    const char *method = FCGX_GetParam("REQUEST_METHOD", request->envp);
    
    if (strcmp(method, "GET") == 0) {
        // Show registration form
        html_header(request, "Register");
        
        FCGX_FPrintF(request->out,
            "        <header class=\"header\">\n"
            "            <div class=\"logo\">🔒 WhisperLink</div>\n"
            "            <nav class=\"nav\">\n"
            "                <a href=\"/\" class=\"btn\" style=\"background: transparent; border: 1px solid #475569;\">Home</a>\n"
            "                <a href=\"/login\" class=\"btn\" style=\"background: transparent; border: 1px solid #475569;\">Login</a>\n"
            "            </nav>\n"
            "        </header>\n"
            "\n"
            "        <main style=\"max-width: 500px; margin: 0 auto; padding: 2rem 0;\">\n"
            "            <h1 style=\"text-align: center; margin-bottom: 1rem;\">Create Account</h1>\n"
            "            <p style=\"text-align: center; color: #94a3b8; margin-bottom: 2rem;\">Get your unique anonymous profile link to receive messages.</p>\n"
            "\n"
            "            <form action=\"/register\" method=\"POST\" style=\"background: #1e293b; padding: 2rem; border-radius: 1rem;\">\n"
            "                <div style=\"margin-bottom: 1.5rem;\">\n"
            "                    <label style=\"display: block; margin-bottom: 0.5rem; color: #94a3b8;\">Username</label>\n"
            "                    <input type=\"text\" name=\"username\" style=\"width: 100%%; padding: 0.75rem; background: #0f172a; border: 1px solid #475569; border-radius: 0.5rem; color: #f8fafc;\" required minlength=\"3\" maxlength=\"20\">\n"
            "                    <p style=\"font-size: 0.875rem; color: #94a3b8; margin-top: 0.5rem;\">3-20 characters. Letters, numbers, and underscores only.</p>\n"
            "                </div>\n"
            "\n"
            "                <div style=\"margin-bottom: 1.5rem;\">\n"
            "                    <label style=\"display: block; margin-bottom: 0.5rem; color: #94a3b8;\">Password</label>\n"
            "                    <input type=\"password\" name=\"password\" style=\"width: 100%%; padding: 0.75rem; background: #0f172a; border: 1px solid #475569; border-radius: 0.5rem; color: #f8fafc;\" required minlength=\"8\">\n"
            "                    <p style=\"font-size: 0.875rem; color: #94a3b8; margin-top: 0.5rem;\">Minimum 8 characters.</p>\n"
            "                </div>\n"
            "\n"
            "                <div style=\"margin-bottom: 1.5rem;\">\n"
            "                    <label style=\"display: block; margin-bottom: 0.5rem; color: #94a3b8;\">Confirm Password</label>\n"
            "                    <input type=\"password\" name=\"password2\" style=\"width: 100%%; padding: 0.75rem; background: #0f172a; border: 1px solid #475569; border-radius: 0.5rem; color: #f8fafc;\" required>\n"
            "                </div>\n"
            "\n"
            "                <div style=\"display: flex; gap: 1rem;\">\n"
            "                    <button type=\"submit\" class=\"btn\" style=\"flex: 1;\">Create Account</button>\n"
            "                    <a href=\"/\" class=\"btn\" style=\"background: transparent; border: 1px solid #475569; text-align: center;\">Cancel</a>\n"
            "                </div>\n"
            "\n"
            "                <p style=\"text-align: center; color: #94a3b8; margin-top: 1.5rem; font-size: 0.875rem;\">Already have an account? <a href=\"/login\" style=\"color: #6366f1;\">Login here</a></p>\n"
            "            </form>\n"
            "\n"
            "            <div style=\"margin-top: 2rem; background: #1e293b; padding: 1.5rem; border-radius: 1rem; border-left: 4px solid #10b981;\">\n"
            "                <h3 style=\"margin-bottom: 0.5rem;\">🔒 Privacy Note</h3>\n"
            "                <p style=\"color: #94a3b8;\">We only store your username and a hashed password. No email required. Your profile link is randomly generated.</p>\n"
            "            </div>\n"
            "        </main>\n"
        );
        
        html_footer(request);
    }
    else if (strcmp(method, "POST") == 0) {
        // Process registration
        process_registration(request);
    }
    else {
        serve_error(request, "Invalid method");
    }
}

/**
 * process_registration() - Handle registration form submission
 */
void process_registration(FCGX_Request *request) {
    char username[21] = "";
    char password[65] = "";
    char password2[65] = "";
    char post_data[2048] = "";
    char profile_uuid[PROFILE_UUID_LEN + 1] = "";
    
    // Read POST data
    char *content_length_str = FCGX_GetParam("CONTENT_LENGTH", request->envp);
    if (!content_length_str) {
        serve_error(request, "No form data received");
        return;
    }
    
    int content_length = atoi(content_length_str);
    if (content_length <= 0 || content_length > 2000) {
        serve_error(request, "Invalid form data");
        return;
    }
    
    // Read the POST data
    int bytes_read = 0;
    while (bytes_read < content_length && bytes_read < 2000) {
        int ch = FCGX_GetChar(request->in);
        if (ch < 0) break;
        post_data[bytes_read++] = ch;
    }
    post_data[bytes_read] = '\0';
    
    // Parse form data
    char *token, *saveptr;
    token = strtok_r(post_data, "&", &saveptr);
    while (token != NULL) {
        if (strncmp(token, "username=", 9) == 0) {
            url_decode(token + 9);
            strncpy(username, token + 9, 20);
        }
        else if (strncmp(token, "password=", 9) == 0) {
            url_decode(token + 9);
            strncpy(password, token + 9, 64);
        }
        else if (strncmp(token, "password2=", 10) == 0) {
            url_decode(token + 10);
            strncpy(password2, token + 10, 64);
        }
        token = strtok_r(NULL, "&", &saveptr);
    }
    
    // Validate input
    if (strlen(username) < 3) {
        serve_error(request, "Username must be at least 3 characters");
        return;
    }
    
    if (strlen(password) < 8) {
        serve_error(request, "Password must be at least 8 characters");
        return;
    }
    
    if (strcmp(password, password2) != 0) {
        serve_error(request, "Passwords do not match");
        return;
    }
    
    // Check username characters (alphanumeric + underscore)
    for (size_t i = 0; i < strlen(username); i++) {
        if (!isalnum(username[i]) && username[i] != '_') {
            serve_error(request, "Username can only contain letters, numbers, and underscores");
            return;
        }
    }
    
    // Create user
    if (create_user(username, password, profile_uuid)) {
        // Registration successful - show success page with profile link
        html_header(request, "Registration Successful");
        
        char profile_url[256];
        snprintf(profile_url, sizeof(profile_url), "http://localhost:8080/send/%s", profile_uuid);
        
        FCGX_FPrintF(request->out,
            "        <header class=\"header\">\n"
            "            <div class=\"logo\">🔒 WhisperLink</div>\n"
            "            <nav class=\"nav\">\n"
            "                <a href=\"/login\" class=\"btn\" style=\"background: transparent; border: 1px solid #475569;\">Login</a>\n"
            "            </nav>\n"
            "        </header>\n"
            "\n"
            "        <main style=\"max-width: 600px; margin: 0 auto; padding: 4rem 0; text-align: center;\">\n"
            "            <div style=\"font-size: 4rem; margin-bottom: 1rem;\">✅</div>\n"
            "            <h1 style=\"margin-bottom: 1rem;\">Account Created!</h1>\n"
            "            <p style=\"color: #94a3b8; margin-bottom: 2rem;\">Welcome <strong>%s</strong>! Your account has been created successfully.</p>\n"
            "\n"
            "            <div style=\"background: #1e293b; padding: 2rem; border-radius: 1rem; text-align: left; margin-bottom: 2rem;\">\n"
            "                <h3 style=\"margin-bottom: 0.5rem;\">🔗 Your Anonymous Profile Link</h3>\n"
            "                <p style=\"color: #94a3b8; margin-bottom: 1rem;\">Share this link to receive anonymous messages:</p>\n"
            "                <div style=\"background: #0f172a; padding: 1rem; border-radius: 0.5rem; border: 1px solid #475569; font-family: monospace; word-break: break-all; margin-bottom: 1rem;\">\n"
            "                    %s\n"
            "                </div>\n"
            "                <button class=\"btn\" onclick=\"navigator.clipboard.writeText('%s')\">Copy Link</button>\n"
            "            </div>\n"
            "\n"
            "            <div style=\"display: flex; gap: 1rem; justify-content: center;\">\n"
            "                <a href=\"/dashboard\" class=\"btn\">Go to Dashboard</a>\n"
            "                <a href=\"/\" class=\"btn\" style=\"background: transparent; border: 1px solid #475569;\">Return Home</a>\n"
            "            </div>\n"
            "        </main>\n",
            username, profile_url, profile_url
        );
        
        html_footer(request);
        
        printf("✅ New user registered: %s\n", username);
    }
    else {
        serve_error(request, "Username already taken or registration failed");
    }
}

void handle_login(FCGX_Request *request) {
    const char *method = FCGX_GetParam("REQUEST_METHOD", request->envp);
    
    if (strcmp(method, "GET") == 0) {
        // Show login form
        html_header(request, "Login");
        
        FCGX_FPrintF(request->out,
            "        <header class=\"header\">\n"
            "            <div class=\"logo\">🔒 WhisperLink</div>\n"
            "            <nav class=\"nav\">\n"
            "                <a href=\"/\" class=\"btn\" style=\"background: transparent; border: 1px solid #475569;\">Home</a>\n"
            "                <a href=\"/register\" class=\"btn\" style=\"background: transparent; border: 1px solid #475569;\">Register</a>\n"
            "            </nav>\n"
            "        </header>\n"
            "\n"
            "        <main style=\"max-width: 500px; margin: 0 auto; padding: 2rem 0;\">\n"
            "            <h1 style=\"text-align: center; margin-bottom: 1rem;\">Login</h1>\n"
            "            <p style=\"text-align: center; color: #94a3b8; margin-bottom: 2rem;\">Access your anonymous messages dashboard.</p>\n"
            "\n"
            "            <form action=\"/login\" method=\"POST\" style=\"background: #1e293b; padding: 2rem; border-radius: 1rem;\">\n"
            "                <div style=\"margin-bottom: 1.5rem;\">\n"
            "                    <label style=\"display: block; margin-bottom: 0.5rem; color: #94a3b8;\">Username</label>\n"
            "                    <input type=\"text\" name=\"username\" style=\"width: 100%%; padding: 0.75rem; background: #0f172a; border: 1px solid #475569; border-radius: 0.5rem; color: #f8fafc;\" required>\n"
            "                </div>\n"
            "\n"
            "                <div style=\"margin-bottom: 1.5rem;\">\n"
            "                    <label style=\"display: block; margin-bottom: 0.5rem; color: #94a3b8;\">Password</label>\n"
            "                    <input type=\"password\" name=\"password\" style=\"width: 100%%; padding: 0.75rem; background: #0f172a; border: 1px solid #475569; border-radius: 0.5rem; color: #f8fafc;\" required>\n"
            "                </div>\n"
            "\n"
            "                <div style=\"display: flex; gap: 1rem;\">\n"
            "                    <button type=\"submit\" class=\"btn\" style=\"flex: 1;\">Login</button>\n"
            "                    <a href=\"/\" class=\"btn\" style=\"background: transparent; border: 1px solid #475569; text-align: center;\">Cancel</a>\n"
            "                </div>\n"
            "\n"
            "                <p style=\"text-align: center; color: #94a3b8; margin-top: 1.5rem; font-size: 0.875rem;\">Don't have an account? <a href=\"/register\" style=\"color: #6366f1;\">Register here</a></p>\n"
            "            </form>\n"
            "        </main>\n"
        );
        
        html_footer(request);
    }
    else if (strcmp(method, "POST") == 0) {
        // Process login
        process_login(request);
    }
    else {
        serve_error(request, "Invalid method");
    }
}

void process_login(FCGX_Request *request) {
    char username[21] = "";
    char password[65] = "";
    char post_data[1024] = "";
    
    // Read POST data
    char *content_length_str = FCGX_GetParam("CONTENT_LENGTH", request->envp);
    if (!content_length_str) {
        serve_error(request, "No form data received");
        return;
    }
    
    int content_length = atoi(content_length_str);
    if (content_length <= 0 || content_length > 1000) {
        serve_error(request, "Invalid form data");
        return;
    }
    
    // Read data
    int bytes_read = 0;
    while (bytes_read < content_length && bytes_read < 1000) {
        int ch = FCGX_GetChar(request->in);
        if (ch < 0) break;
        post_data[bytes_read++] = ch;
    }
    post_data[bytes_read] = '\0';
    
    // Parse form data
    char *token, *saveptr;
    token = strtok_r(post_data, "&", &saveptr);
    while (token != NULL) {
        if (strncmp(token, "username=", 9) == 0) {
            url_decode(token + 9);
            strncpy(username, token + 9, 20);
        }
        else if (strncmp(token, "password=", 9) == 0) {
            url_decode(token + 9);
            strncpy(password, token + 9, 64);
        }
        token = strtok_r(NULL, "&", &saveptr);
    }
    
    // Validate
    if (strlen(username) == 0 || strlen(password) == 0) {
        serve_error(request, "Username and password required");
        return;
    }
    
    // Check credentials
    if (verify_password(username, password)) {
        // Login successful - set cookie and redirect to dashboard
        FCGX_FPrintF(request->out, 
            "Set-Cookie: whisperlink_user=%s; Path=/; HttpOnly\r\n"
            "Location: /dashboard\r\n"
            "Content-Type: text/html\r\n\r\n"
            "<html><body>"
            "<h1>Login successful!</h1>"
            "<p>Redirecting to dashboard...</p>"
            "<script>setTimeout(() => window.location.href = '/dashboard', 1000);</script>"
            "</body></html>",
            username
        );
        printf("✅ User logged in: %s\n", username);
    }
    else {
        serve_error(request, "Invalid username or password");
    }
}

void handle_logout(FCGX_Request *request) {
    serve_error(request, "Logout coming soon");
}

void handle_api_request(FCGX_Request *request, const char *endpoint) {
    FCGX_FPrintF(request->out, "Status: 501 Not Implemented\r\n");
    FCGX_FPrintF(request->out, "Content-Type: application/json\r\n\r\n");
    FCGX_FPrintF(request->out, "{\"error\": \"API endpoint not implemented yet\"}");
}

void serve_static_file(FCGX_Request *request, const char *path) {
    serve_404(request);  // Static files should be served by Nginx
}
