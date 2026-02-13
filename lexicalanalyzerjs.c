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

// JavaScript Keywords (ES6+)
const char *keywords[] = {
    "break", "case", "catch", "class", "const", "continue", "debugger",
    "default", "delete", "do", "else", "export", "extends", "finally",
    "for", "function", "if", "import", "in", "instanceof", "new",
    "return", "super", "switch", "this", "throw", "try", "typeof",
    "var", "void", "while", "with", "yield", "let", "static", "enum",
    "await", "async", "true", "false", "null", "undefined"};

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
   while (peekChar() == ' ' || peekChar() == '\t' || peekChar() == '\n')
      advanceChar();

   tk.row = row;
   tk.col = col;
   int LB = FP;
   char c = advanceChar();

   if (c == '\0')
   {
      strcpy(tk.type, "EOF");
      return tk;
   }

   // Comments (// and /* */) - same as C
   if (c == '/' && peekChar() == '/')
   {
      while (peekChar() != '\n' && peekChar() != '\0')
         advanceChar();
      goto start;
   }
   if (c == '/' && peekChar() == '*')
   {
      advanceChar();
      while (!(buffer[FP] == '*' && buffer[FP + 1] == '/') && FP < bufSize)
         advanceChar();
      advanceChar();
      advanceChar();
      goto start;
   }

   /* Identifiers and Keywords */
   if (isalpha(c) || c == '_' || c == '$')
   { // JS allows $ in IDs
      while (isalnum(peekChar()) || peekChar() == '_' || peekChar() == '$')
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

   /* String Literals (incl. Template Literals ` ) */
   if (c == '"' || c == '\'' || c == '`')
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

   /* Multi-char Operators (===, !==, =>, ??, ?.) */
   if (c == '=' && peekChar() == '>')
   {
      advanceChar();
      strcpy(tk.lexeme, "=>");
      strcpy(tk.type, "ARROW_OP");
      return tk;
   }
   if ((c == '=' || c == '!') && buffer[FP] == '=' && buffer[FP + 1] == '=')
   {
      advanceChar();
      advanceChar();
      int len = FP - LB;
      strncpy(tk.lexeme, buffer + LB, len);
      tk.lexeme[len] = '\0';
      strcpy(tk.type, "STRICT_REL_OP");
      return tk;
   }
   if (c == '?' && peekChar() == '.')
   {
      advanceChar();
      strcpy(tk.lexeme, "?.");
      strcpy(tk.type, "OPT_CHAIN_OP");
      return tk;
   }

   /* Standard C-style Operators */
   if (strchr("+-*/%=><!&|", c))
   {
      if (peekChar() == '=' || peekChar() == c)
         advanceChar();
      int len = FP - LB;
      strncpy(tk.lexeme, buffer + LB, len);
      tk.lexeme[len] = '\0';
      strcpy(tk.type, "OPERATOR");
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
   FILE *fp = fopen("sample.js", "r");
   if (!fp)
   {
      printf("File cannot be opened\n");
      return 0;
   }
   struct token tk;
   printf("\n----- JAVASCRIPT TOKENS -----\n");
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