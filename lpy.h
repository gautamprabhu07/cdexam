#ifndef LA_H
#define LA_H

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
static int bufSize = 0, LB = 0, FP = 0, row = 1, col = 1, initialized = 0;

static const char *keywords[] = {
    "def", "if", "else", "elif", "while", "for", "return", "import",
    "class", "from", "as", "try", "except", "print", "in", "is", "None"};

static int keywordCount = sizeof(keywords) / sizeof(keywords[0]);

static void loadBuffer(FILE *fp)
{
   bufSize = fread(buffer, 1, BUFFER_SIZE - 1, fp);
   buffer[bufSize] = '\0';
}

static char advanceChar()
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

static char peekChar() { return buffer[FP]; }

static int isKeyword(char *str)
{
   for (int i = 0; i < keywordCount; i++)
      if (strcmp(str, keywords[i]) == 0)
         return 1;
   return 0;
}

static int isSpecialSymbol(char c)
{
   // Added ':' for Python function/loop definitions
   return (c == '(' || c == ')' || c == '[' || c == ']' || c == ',' || c == ':');
}

static void skipWhiteSpace()
{
   while (peekChar() == ' ' || peekChar() == '\t' || peekChar() == '\n')
      advanceChar();
}

static struct token getNextToken(FILE *fp)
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
   LB = FP;
   char c = advanceChar();

   if (c == '\0')
   {
      strcpy(tk.type, "EOF");
      return tk;
   }

   /* Python Comments */
   if (c == '#')
   {
      while (peekChar() != '\n' && peekChar() != '\0')
         advanceChar();
      goto start;
   }

   /* Identifiers */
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

   /* Simple Assignment & Relational */
   if (c == '=')
   {
      if (peekChar() == '=')
      {
         advanceChar();
         strcpy(tk.type, "REL_OP");
         strcpy(tk.lexeme, "==");
      }
      else
      {
         strcpy(tk.type, "ASSIGN_OP");
         strcpy(tk.lexeme, "=");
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
#endif