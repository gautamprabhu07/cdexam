#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define BUFFER_SIZE 4096
#define MAX_LEXEME 100

struct token
{
   char lexeme[MAX_LEXEME];
   char type[20];
   int row;
   int col;
};

static char buffer[BUFFER_SIZE];
static int bufSize = 0, FP = 0, row = 1, col = 1, initialized = 0;

// Perl specific keywords
const char *keywords[] = {
    "my", "our", "local", "sub", "if", "else", "elsif", "unless",
    "while", "until", "for", "foreach", "return", "next", "last",
    "print", "say", "die", "use", "package", "strict", "warnings"};

int keywordCount = sizeof(keywords) / sizeof(keywords[0]);

void loadBuffer(FILE *fp)
{
   bufSize = fread(buffer, 1, BUFFER_SIZE - 1, fp);
   buffer[bufSize] = '\0';
}

char advanceChar()
{
   char c = buffer[FP++];
   if (c == '\n')
   {
      row++;
      col = 1;
   }
   else
      col++;
   return c;
}

char peekChar() { return buffer[FP]; }

int isKeyword(char *str)
{
   for (int i = 0; i < keywordCount; i++)
      if (strcmp(str, keywords[i]) == 0)
         return 1;
   return 0;
}

int isSpecialSymbol(char c)
{
   return (c == '(' || c == ')' || c == '{' || c == '}' || c == '[' || c == ']' || c == ';' || c == ',');
}

void skipWhiteSpace()
{
   while (peekChar() == ' ' || peekChar() == '\t' || peekChar() == '\n')
      advanceChar();
}

// In Perl, # is the only comment type
void skipComment()
{
   while (peekChar() != '\n' && peekChar() != '\0')
      advanceChar();
}

struct token getNextToken(FILE *fp)
{
   struct token tk;
   if (!initialized)
   {
      loadBuffer(fp);
      initialized = 1;
   }

start:
   skipWhiteSpace();
   tk.row = row;
   tk.col = col;
   int LB = FP;
   char c = advanceChar();

   if (c == '\0')
   {
      strcpy(tk.type, "EOF");
      return tk;
   }

   // Perl Comment Handler
   if (c == '#')
   {
      skipComment();
      goto start;
   }

   /* Handle Perl Variables (Sigils: $, @, %) */
   if (c == '$' || c == '@' || c == '%')
   {
      while (isalnum(peekChar()) || peekChar() == '_')
         advanceChar();
      int len = FP - LB;
      strncpy(tk.lexeme, buffer + LB, len);
      tk.lexeme[len] = '\0';
      strcpy(tk.type, "VARIABLE");
      return tk;
   }

   /* Handle Identifiers and Keywords */
   if (isalpha(c) || c == '_')
   {
      while (isalnum(peekChar()) || peekChar() == '_')
         advanceChar();
      int len = FP - LB;
      strncpy(tk.lexeme, buffer + LB, len);
      tk.lexeme[len] = '\0';
      strcpy(tk.type, isKeyword(tk.lexeme) ? "KEYWORD" : "ID");
      return tk;
   }

   /* Numbers */
   if (isdigit(c))
   {
      while (isdigit(peekChar()) || peekChar() == '.')
         advanceChar();
      int len = FP - LB;
      strncpy(tk.lexeme, buffer + LB, len);
      tk.lexeme[len] = '\0';
      strcpy(tk.type, "NUM");
      return tk;
   }

   /* String concatenation (.) and Range (..) */
   if (c == '.')
   {
      if (peekChar() == '.')
      {
         advanceChar();
         strcpy(tk.lexeme, "..");
         strcpy(tk.type, "RANGE_OP");
      }
      else
      {
         strcpy(tk.lexeme, ".");
         strcpy(tk.type, "CONCAT_OP");
      }
      return tk;
   }

   /* Strings */
   if (c == '"' || c == '\'')
   {
      char quote = c;
      while (peekChar() != quote && peekChar() != '\0')
         advanceChar();
      advanceChar();
      int len = FP - LB;
      strncpy(tk.lexeme, buffer + LB, len);
      tk.lexeme[len] = '\0';
      strcpy(tk.type, "STRING");
      return tk;
   }

   /* Special Symbols and Arithmetic */
   if (isSpecialSymbol(c))
   {
      tk.lexeme[0] = c;
      tk.lexeme[1] = '\0';
      strcpy(tk.type, "SYMBOL");
      return tk;
   }

   if (strchr("+-*/%=", c))
   {
      tk.lexeme[0] = c;
      if (peekChar() == '=')
      {
         tk.lexeme[1] = advanceChar();
         tk.lexeme[2] = '\0';
         strcpy(tk.type, "ASSIGN_OP");
      }
      else
      {
         tk.lexeme[1] = '\0';
         strcpy(tk.type, "ARITH_OP");
      }
      return tk;
   }

   tk.lexeme[0] = c;
   tk.lexeme[1] = '\0';
   strcpy(tk.type, "UNKNOWN");
   return tk;
}

int main()
{
   FILE *fp = fopen("sample.pl", "r");
   if (!fp)
   {
      printf("File cannot be opened\n");
      return 0;
   }
   struct token tk;
   printf("\n----- PERL TOKENS -----\n");
   while (1)
   {
      tk = getNextToken(fp);
      if (strcmp(tk.type, "EOF") == 0)
         break;
      printf("<%s, %s, Row: %d, Col: %d>\n", tk.lexeme, tk.type, tk.row, tk.col);
   }
   fclose(fp);
   return 0;
}