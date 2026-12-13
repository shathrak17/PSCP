#include <stdio.h>
 #include <stdlib.h>
 #include <string.h>
 #include <ctype.h>
 #include <openssl/evp.h>
 #include <openssl/rand.h>
 #include <openssl/crypto.h>

 #define SALT_SIZE 16
 #define IV_SIZE 12
 #define KEY_SIZE 32
 #define TAG_SIZE 16
 #define MAX_TEXT 4096
 #define MAX_DATA (SALT_SIZE + IV_SIZE + MAX_TEXT + TAG_SIZE)
 #define MAX_HEX (MAX_DATA * 2 + 1)
 #define INPUT_SIZE 20000

 void derive_key(const char *password,
                 const unsigned char *salt,
                 unsigned char *key)
 {
     if (PKCS5_PBKDF2_HMAC(
         password, strlen(password),
         salt, SALT_SIZE,
         200000, EVP_sha256(),
         KEY_SIZE, key) != 1)
     {
         fprintf(stderr, "Key generation failed!\n");
         exit(EXIT_FAILURE);
     }
 }

 int encrypt_message(const char *message,
                     const char *password,
                     unsigned char *output,
                     int *output_len)
 {
     unsigned char salt[SALT_SIZE];
     unsigned char iv[IV_SIZE];
     unsigned char key[KEY_SIZE];
     unsigned char tag[TAG_SIZE];

     int len = 0;
     int cipher_len = 0;

     EVP_CIPHER_CTX *ctx = EVP_CIPHER_CTX_new();

     if (!ctx)
         return 0;

     if (RAND_bytes(salt, SALT_SIZE) != 1 ||
         RAND_bytes(iv, IV_SIZE) != 1)
         goto error;




                                                                




     derive_key(password, salt, key);

     if (EVP_EncryptInit_ex(ctx, EVP_aes_256_gcm(),
                            NULL, NULL, NULL) != 1)
         goto error;

     if (EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_IVLEN,
                             IV_SIZE, NULL) != 1)
         goto error;

     if (EVP_EncryptInit_ex(ctx, NULL, NULL, key, iv) != 1)
         goto error;

     if (EVP_EncryptUpdate(ctx,
                           output + SALT_SIZE + IV_SIZE,
                           &len,
                           (const unsigned char *)message,
                           strlen(message)) != 1)
         goto error;

     cipher_len = len;

     if (EVP_EncryptFinal_ex(ctx,
                             output + SALT_SIZE + IV_SIZE +
                             cipher_len, &len) != 1)
         goto error;

     cipher_len += len;

     if (EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_GET_TAG,
                             TAG_SIZE, tag) != 1)
         goto error;

     memcpy(output, salt, SALT_SIZE);
     memcpy(output + SALT_SIZE, iv, IV_SIZE);

     memcpy(output + SALT_SIZE + IV_SIZE + cipher_len,
            tag, TAG_SIZE);

     *output_len = SALT_SIZE + IV_SIZE +
                   cipher_len + TAG_SIZE;

     OPENSSL_cleanse(key, sizeof(key));
     EVP_CIPHER_CTX_free(ctx);

     return 1;

 error:

     OPENSSL_cleanse(key, sizeof(key));
     EVP_CIPHER_CTX_free(ctx);

     return 0;




                                                              




 }

 int decrypt_message(const unsigned char *input,
                     int input_len,
                     const char *password,
                     unsigned char *output,
                     int *output_len)
 {
     unsigned char salt[SALT_SIZE];
     unsigned char iv[IV_SIZE];
     unsigned char key[KEY_SIZE];
     unsigned char tag[TAG_SIZE];

     int len = 0;
     int plain_len = 0;

     EVP_CIPHER_CTX *ctx;

     if (input_len < SALT_SIZE + IV_SIZE + TAG_SIZE ||
         input_len > MAX_DATA)
         return 0;

     memcpy(salt, input, SALT_SIZE);
     memcpy(iv, input + SALT_SIZE, IV_SIZE);

     int cipher_len =
         input_len - SALT_SIZE - IV_SIZE - TAG_SIZE;

     memcpy(tag,
            input + SALT_SIZE + IV_SIZE + cipher_len,
            TAG_SIZE);

     derive_key(password, salt, key);

     ctx = EVP_CIPHER_CTX_new();

     if (!ctx)
     {
         OPENSSL_cleanse(key, sizeof(key));
         return 0;
     }

     if (EVP_DecryptInit_ex(ctx, EVP_aes_256_gcm(),
                            NULL, NULL, NULL) != 1)
         goto error;

     if (EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_IVLEN,
                             IV_SIZE, NULL) != 1)
         goto error;

     if (EVP_DecryptInit_ex(ctx, NULL, NULL, key, iv) != 1)
         goto error;
     if (EVP_DecryptUpdate(ctx, output, &len,




                                                              




                            input + SALT_SIZE + IV_SIZE,
                            cipher_len) != 1)
          goto error;

     plain_len = len;

     if (EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_TAG,
                             TAG_SIZE, tag) != 1)
         goto error;

     int result = EVP_DecryptFinal_ex(
         ctx, output + plain_len, &len);

     EVP_CIPHER_CTX_free(ctx);
     OPENSSL_cleanse(key, sizeof(key));

     if (result != 1)
     {
         OPENSSL_cleanse(output, MAX_TEXT + 1);
         return 0;
     }

     plain_len += len;
     output[plain_len] = '\0';
     *output_len = plain_len;

     return 1;

 error:

     EVP_CIPHER_CTX_free(ctx);
     OPENSSL_cleanse(key, sizeof(key));
     OPENSSL_cleanse(output, MAX_TEXT + 1);

     return 0;
 }

 /* Accept hexadecimal characters and ignore whitespace. */

 int hex_to_bytes(const char *hex,
                  unsigned char *data,
                  int *data_len)
 {
     int high = -1;
     int count = 0;

     for (size_t i = 0; hex[i] != '\0'; i++)
     {
         unsigned char c = (unsigned char)hex[i];

          if (isspace(c))
              continue;
          int value;




                                                              




         if (c >= '0' && c <= '9')
              value = c - '0';
         else if (c >= 'A' && c <= 'F')
              value = c - 'A' + 10;
         else if (c >= 'a' && c <= 'f')
              value = c - 'a' + 10;
         else
              return 0;

         if (high == -1)
         {
              high = value;
         }
         else
         {
              if (count >= MAX_DATA)
                  return 0;

             data[count++] = (unsigned char)(high * 16 + value);
             high = -1;
         }
     }

     if (high != -1 || count < SALT_SIZE + IV_SIZE + TAG_SIZE)
         return 0;

     *data_len = count;

     return 1;
 }

 /* Read pasted hexadecimal message, including multiple lines. */

 int read_hex_message(char *buffer, size_t capacity)
 {
     size_t used = 0;
     char line[4096];

     printf("Paste encrypted message (HEX).\n");
     printf("Press ENTER on an empty line when finished:\n");

     while (fgets(line, sizeof(line), stdin))
     {
         if (strcmp(line, "\n") == 0 ||
             strcmp(line, "\r\n") == 0)
             break;

         size_t len = strlen(line);

         if (used + len >= capacity)
         {
             printf("Encrypted message is too long!\n");
             return 0;




                                                                    




         }

         memcpy(buffer + used, line, len);
         used += len;
         buffer[used] = '\0';
     }

     return used > 0;
 }

 int main()
 {
     int choice;
     int encrypted_len;
     int decrypted_len;

     char message[MAX_TEXT];
     char password[256];
     char hex_input[INPUT_SIZE];

     unsigned char encrypted[MAX_DATA];
     unsigned char decrypted[MAX_TEXT + 1];

     while (1)
     {
         printf("\n====================================\n");
         printf(" SECURE MESSAGE ENCRYPTION SYSTEM\n");
         printf("====================================\n");

         printf("1. Encrypt Message\n");
         printf("2. Decrypt Message\n");
         printf("3. Exit\n");

         printf("\nEnter your choice: ");

         char choice_input[32];

         if (!fgets(choice_input, sizeof(choice_input), stdin))
             break;

         char *end;
         long selected = strtol(choice_input, &end, 10);

         while (isspace((unsigned char)*end))
             end++;

         if (*end != '\0' || selected < 1 || selected > 3)
         {
             printf("Invalid choice!\n");
             continue;
         }

         choice = (int)selected;




                                                                  




       switch (choice)
       {
           case 1:

               printf("\n========== ENCRYPTION ==========\n");

               printf("Enter your message: ");

               if (!fgets(message, sizeof(message), stdin))
                   goto finish;

               message[strcspn(message, "\r\n")] = '\0';

               if (strlen(message) == 0)
               {
                   printf("Message cannot be empty!\n");
                   break;
               }

               printf("Enter password (minimum 8 characters): ");

               if (!fgets(password, sizeof(password), stdin))
                   goto finish;

               password[strcspn(password, "\r\n")] = '\0';

               if (strlen(password) < 8)
               {
                   printf("Password must contain 8 characters!\n");
                   OPENSSL_cleanse(password, sizeof(password));
                   break;
               }

               if (encrypt_message(message, password,
                                   encrypted, &encrypted_len))
               {
                   printf("\nEncrypted Message:\n");

                   for (int i = 0; i < encrypted_len; i++)
                       printf("%02X", encrypted[i]);

                   printf("\n\nEncryption Successful!\n");
                   printf("Copy the complete HEX message.\n");
               }
               else
               {
                   printf("Encryption failed!\n");
               }

               OPENSSL_cleanse(password, sizeof(password));
               OPENSSL_cleanse(message, sizeof(message));
               OPENSSL_cleanse(encrypted, sizeof(encrypted));
               break;




                                                                      




           case 2:

               printf("\n========== DECRYPTION ==========\n");

               memset(hex_input, 0, sizeof(hex_input));

               if (!read_hex_message(hex_input,
                                     sizeof(hex_input)))
               {
                   printf("No encrypted message received!\n");
                   break;
               }

               if (!hex_to_bytes(hex_input,
                                 encrypted, &encrypted_len))
               {
                   printf("Invalid encrypted message!\n");
                   printf("Check that you copied the complete HEX output.\n");
                   break;
               }

               printf("\nEncrypted message received successfully!\n");

               printf("Enter password: ");

               if (!fgets(password, sizeof(password), stdin))
                   goto finish;

               password[strcspn(password, "\r\n")] = '\0';

               if (decrypt_message(encrypted, encrypted_len,
                                    password, decrypted, &decrypted_len))
               {
                    printf("\nDecrypted Message:\n\n");
                    printf("%s\n", decrypted);
                    printf("\nDecryption Successful!\n");
               }
               else
               {
                    printf("\nDecryption Failed!\n");
                    printf("Wrong password or modified message!\n");
               }

               OPENSSL_cleanse(password, sizeof(password));
               OPENSSL_cleanse(encrypted, sizeof(encrypted));
               OPENSSL_cleanse(decrypted, sizeof(decrypted));
               OPENSSL_cleanse(hex_input, sizeof(hex_input));

               break;

           case 3:

               printf("\nThank you for using the system!\n");




                                                                                 




                 goto finish;
           }
     }

 finish:

     OPENSSL_cleanse(password, sizeof(password));
     OPENSSL_cleanse(message, sizeof(message));
     OPENSSL_cleanse(encrypted, sizeof(encrypted));
     OPENSSL_cleanse(decrypted, sizeof(decrypted));

     return 0;
 }
