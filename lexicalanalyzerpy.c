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

// Python Keywords
const char *keywords[] = {
    "False", "None", "True", "and", "as", "assert", "break", "class",
    "continue", "def", "del", "elif", "else", "except", "finally",
    "for", "from", "global", "if", "import", "in", "is", "lambda",
    "nonlocal", "not", "or", "pass", "raise", "return", "try", "while",
    "with", "yield", "print", "range"};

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

// Python-specific symbols (added colon)
int isSpecialSymbol(char c)
{
   return (c == '(' || c == ')' || c == '{' || c == '}' ||
           c == '[' || c == ']' || c == ';' || c == ',' || c == ':');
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
   // In Python, we can't just skip all whitespace blindly because
   // indentation matters, but for a basic token-only lexer:
   while (peekChar() == ' ' || peekChar() == '\t' || peekChar() == '\n')
   {
      advanceChar();
   }

   tk.row = row;
   tk.col = col;
   int LB = FP;
   char c = advanceChar();

   if (c == '\0')
   {
      strcpy(tk.type, "EOF");
      return tk;
   }

   // Python Comment (#)
   if (c == '#')
   {
      while (peekChar() != '\n' && peekChar() != '\0')
         advanceChar();
      goto start;
   }

   /* Identifiers and Keywords */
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

   /* Numeric Literals */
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

   /* String Literals (Single and Double quotes) */
   if (c == '"' || c == '\'')
   {
      char quote = c;
      // Note: Basic handler, does not do triple-quotes
      while (peekChar() != quote && peekChar() != '\0')
         advanceChar();
      advanceChar();
      int len = FP - LB;
      strncpy(tk.lexeme, buffer + LB, len);
      tk.lexeme[len] = '\0';
      strcpy(tk.type, "STRING");
      return tk;
   }

   /* Python Operators (**, //, ==, !=, >=, <=) */
   if (strchr("=+-*/%><!", c))
   {
      tk.lexeme[0] = c;
      char next = peekChar();
      if ((c == '*' && next == '*') || (c == '/' && next == '/') || (next == '='))
      {
         tk.lexeme[1] = advanceChar();
         tk.lexeme[2] = '\0';
         if (tk.lexeme[1] == '=')
            strcpy(tk.type, "REL_OP");
         else
            strcpy(tk.type, "ARITH_OP");
      }
      else
      {
         tk.lexeme[1] = '\0';
         strcpy(tk.type, (c == '=') ? "ASSIGN_OP" : "ARITH_OP");
      }
      return tk;
   }

   if (isSpecialSymbol(c))
   {
      tk.lexeme[0] = c;
      tk.lexeme[1] = '\0';
      strcpy(tk.type, "SYMBOL");
      return tk;
   }

   tk.lexeme[0] = c;
   tk.lexeme[1] = '\0';
   strcpy(tk.type, "UNKNOWN");
   return tk;
}

int main()
{
   FILE *fp = fopen("sample.py", "r");
   if (!fp)
   {
      printf("File cannot be opened\n");
      return 0;
   }
   struct token tk;
   printf("\n----- PYTHON TOKENS -----\n");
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