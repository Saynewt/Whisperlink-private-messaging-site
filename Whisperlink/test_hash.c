#include <stdio.h>
#include <string.h>
#include <openssl/evp.h>

int main() {
    char password[] = "testpass123";
    unsigned char hash[32];
    EVP_MD_CTX *mdctx = EVP_MD_CTX_new();
    
    EVP_DigestInit_ex(mdctx, EVP_sha256(), NULL);
    EVP_DigestUpdate(mdctx, password, strlen(password));
    
    unsigned int hash_len;
    EVP_DigestFinal_ex(mdctx, hash, &hash_len);
    EVP_MD_CTX_free(mdctx);
    
    printf("Hash of '%s':\n", password);
    for (unsigned int i = 0; i < hash_len; i++) {
        printf("%02x", hash[i]);
    }
    printf("\n");
    
    return 0;
}
