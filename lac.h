#ifndef LA_H
#define LA_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define BUFFER_SIZE 4096
#define MAX_LEXEME 100

/* ================= TOKEN STRUCT ================= */

struct token
{
   char lexeme[MAX_LEXEME];
   char type[20];
   int row;
   int col;
};

/* ================= GLOBALS (STATIC) ================= */

static char buffer[BUFFER_SIZE];
static int bufSize = 0;
static int LB = 0, FP = 0;
static int row = 1, col = 1;
static int initialized = 0;

/* ================= KEYWORDS ================= */

static const char *keywords[] = {
    "int", "float", "double", "char", "void", "long", "short", "signed", "unsigned",
    "if", "else", "while", "for", "do", "switch", "case", "default",
    "break", "continue", "return", "goto",
    "auto", "register", "static", "extern", "const", "volatile",
    "struct", "union", "enum", "typedef", "sizeof",
    "printf", "scanf", "malloc", "free", "strlen", "strcpy", "strcmp", "exit",
    "main"};

static int keywordCount = sizeof(keywords) / sizeof(keywords[0]);

/* ================= BUFFER FUNCTIONS ================= */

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
   {
      col++;
   }
   return c;
}

static char peekChar()
{
   return buffer[FP];
}

/* ================= HELPER FUNCTIONS ================= */

static int isKeyword(char *str)
{
   for (int i = 0; i < keywordCount; i++)
      if (strcmp(str, keywords[i]) == 0)
         return 1;
   return 0;
}

static int isSpecialSymbol(char c)
{
   return (c == '(' || c == ')' || c == '{' || c == '}' ||
           c == '[' || c == ']' || c == ';' || c == ',');
}

static void skipWhiteSpace()
{
   while (peekChar() == ' ' || peekChar() == '\t' || peekChar() == '\n')
      advanceChar();
}

static void skipSingleLineComment()
{
   while (advanceChar() != '\n')
      ;
}

static void skipMultiLineComment()
{
   char c;
   while (FP < bufSize)
   {
      c = advanceChar();
      if (c == '*' && peekChar() == '/')
      {
         advanceChar();
         break;
      }
   }
}

static void skipPreprocessor()
{
   while (advanceChar() != '\n')
      ;
}

/* ================= LEXICAL ANALYZER ================= */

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

   /* EOF */
   if (c == '\0')
   {
      strcpy(tk.type, "EOF");
      return tk;
   }

   /* Preprocessor */
   if (c == '#')
   {
      skipPreprocessor();
      goto start;
   }

   /* Comments */
   if (c == '/')
   {
      if (peekChar() == '/')
      {
         advanceChar();
         skipSingleLineComment();
         goto start;
      }
      if (peekChar() == '*')
      {
         advanceChar();
         skipMultiLineComment();
         goto start;
      }
   }

   /* Character literal */
   if (c == '\'')
   {
      while (peekChar() != '\'' && peekChar() != '\0')
         advanceChar();
      advanceChar();

      int len = FP - LB;
      strncpy(tk.lexeme, buffer + LB, len);
      tk.lexeme[len] = '\0';

      strcpy(tk.type, "CHAR_LITERAL");
      return tk;
   }

   /* String literal */
   if (c == '"')
   {
      while (peekChar() != '"' && peekChar() != '\0')
         advanceChar();
      advanceChar();

      int len = FP - LB;
      strncpy(tk.lexeme, buffer + LB, len);
      tk.lexeme[len] = '\0';

      strcpy(tk.type, "STRING_LITERAL");
      return tk;
   }

   /* Identifier / Keyword */
   if (isalpha(c) || c == '_')
   {
      while (isalnum(peekChar()) || peekChar() == '_')
         advanceChar();

      int len = FP - LB;
      strncpy(tk.lexeme, buffer + LB, len);
      tk.lexeme[len] = '\0';

      if (isKeyword(tk.lexeme))
         strcpy(tk.type, "KEYWORD");
      else
         strcpy(tk.type, "ID");

      return tk;
   }

   /* Number */
   if (isdigit(c))
   {
      while (isdigit(peekChar()))
         advanceChar();
      if (peekChar() == '.')
      {
         advanceChar();
         while (isdigit(peekChar()))
            advanceChar();
      }

      int len = FP - LB;
      strncpy(tk.lexeme, buffer + LB, len);
      tk.lexeme[len] = '\0';

      strcpy(tk.type, "NUM");
      return tk;
   }

   /* Relational operators */
   if ((c == '=' && peekChar() == '=') || (c == '!' && peekChar() == '=') ||
       (c == '<' && peekChar() == '=') || (c == '>' && peekChar() == '='))
   {
      advanceChar();
      strncpy(tk.lexeme, buffer + LB, 2);
      tk.lexeme[2] = '\0';
      strcpy(tk.type, "REL_OP");
      return tk;
   }

   /* Logical operators */
   if ((c == '&' && peekChar() == '&') || (c == '|' && peekChar() == '|'))
   {
      advanceChar();
      strncpy(tk.lexeme, buffer + LB, 2);
      tk.lexeme[2] = '\0';
      strcpy(tk.type, "LOGICAL_OP");
      return tk;
   }

   /* Increment / Decrement */
   if ((c == '+' && peekChar() == '+') || (c == '-' && peekChar() == '-'))
   {
      advanceChar();
      tk.lexeme[0] = c;
      tk.lexeme[1] = c;
      tk.lexeme[2] = '\0';
      strcpy(tk.type, "ARITH_OP");
      return tk;
   }

   /* Assignment */
   if ((c == '+' || c == '-' || c == '*' || c == '/' || c == '%') && peekChar() == '=')
   {
      advanceChar();
      tk.lexeme[0] = c;
      tk.lexeme[1] = '=';
      tk.lexeme[2] = '\0';
      strcpy(tk.type, "ASSIGN_OP");
      return tk;
   }

   /* Arithmetic */
   if (c == '+' || c == '-' || c == '*' || c == '/' || c == '%')
   {
      tk.lexeme[0] = c;
      tk.lexeme[1] = '\0';
      strcpy(tk.type, "ARITH_OP");
      return tk;
   }

   /* Relational */
   if (c == '<' || c == '>')
   {
      tk.lexeme[0] = c;
      tk.lexeme[1] = '\0';
      strcpy(tk.type, "REL_OP");
      return tk;
   }

   if (c == '=')
   {
      tk.lexeme[0] = c;
      tk.lexeme[1] = '\0';
      strcpy(tk.type, "ASSIGN_OP");
      return tk;
   }

   /* Symbols */
   if (isSpecialSymbol(c))
   {
      tk.lexeme[0] = c;
      tk.lexeme[1] = '\0';
      strcpy(tk.type, "SYMBOL");
      return tk;
   }

   /* Unknown */
   tk.lexeme[0] = c;
   tk.lexeme[1] = '\0';
   strcpy(tk.type, "UNKNOWN");
   return tk;
}

#endif /* LA_H */