/* A Bison parser, made by GNU Bison 3.8.2.  */

/* Bison implementation for Yacc-like parsers in C

   Copyright (C) 1984, 1989-1990, 2000-2015, 2018-2021 Free Software Foundation,
   Inc.

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program.  If not, see <https://www.gnu.org/licenses/>.  */

/* As a special exception, you may create a larger work that contains
   part or all of the Bison parser skeleton and distribute that work
   under terms of your choice, so long as that work isn't itself a
   parser generator using the skeleton or a modified version thereof
   as a parser skeleton.  Alternatively, if you modify or redistribute
   the parser skeleton itself, you may (at your option) remove this
   special exception, which will cause the skeleton and the resulting
   Bison output files to be licensed under the GNU General Public
   License without this special exception.

   This special exception was added by the Free Software Foundation in
   version 2.2 of Bison.  */

/* C LALR(1) parser skeleton written by Richard Stallman, by
   simplifying the original so-called "semantic" parser.  */

/* DO NOT RELY ON FEATURES THAT ARE NOT DOCUMENTED in the manual,
   especially those whose name start with YY_ or yy_.  They are
   private implementation details that can be changed or removed.  */

/* All symbols defined below should begin with yy or YY, to avoid
   infringing on user name space.  This should be done even for local
   variables, as they might otherwise be expanded by user macros.
   There are some unavoidable exceptions within include files to
   define necessary library symbols; they are noted "INFRINGES ON
   USER NAME SPACE" below.  */

/* Identify Bison output, and Bison version.  */
#define YYBISON 30802

/* Bison version string.  */
#define YYBISON_VERSION "3.8.2"

/* Skeleton name.  */
#define YYSKELETON_NAME "yacc.c"

/* Pure parsers.  */
#define YYPURE 0

/* Push parsers.  */
#define YYPUSH 0

/* Pull parsers.  */
#define YYPULL 1




/* First part of user prologue.  */
#line 6 "parser.y"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "symbol_table.h"
#include "ir.h"

int yylex(void);
void yyerror(const char *s);

extern int count_line;
extern char *yytext;
extern FILE *yyin;

char current_scope[MAX_SCOPE] = "global";

int semantic_errors = 0;

int current_function_registered = 0;
SymbolType current_function_return_type = TYPE_VOID;

char current_function_name[MAX_NAME] = "";
int current_function_line = 0;

ASTNode *syntax_tree = NULL;


/* Cria um nó com nome formatado */
static ASTNode* create_named_node(
    const char *prefix,
    const char *name,
    int line
)
{
    char label[MAX_NAME * 2];

    snprintf(label, sizeof(label), "%s%s", prefix, name);

    return ast_create(label, line);
}


/* Adiciona um filho a um nó */
static void add_node(ASTNode *parent, ASTNode *child)
{
    if (parent != NULL && child != NULL)
        ast_add_child(parent, child);
}


/* Registra um erro semantico */
void semantic_error(const char *identifier, int line)
{
    fprintf(stderr,
            "ERRO SEMÂNTICO: %s LINHA: %d\n",
            identifier,
            line);

    semantic_errors++;
}


/* Procura no escopo atual e depois no global */
Symbol* lookup_visible_symbol(const char *name)
{
    Symbol *symbol;

    symbol = lookup_symbol(name, current_scope);

    if (symbol != NULL)
        return symbol;

    if (strcmp(current_scope, "global") != 0)
        return lookup_symbol(name, "global");

    return NULL;
}


/* Verifica se uma expressao e um inteiro escalar */
void check_int_scalar(ExprInfo expr, const char *identifier)
{
    if (expr.type != TYPE_INT || expr.is_array)
        semantic_error(identifier, expr.line);
}


/* Verifica return sem expressao */
void check_empty_return(int line)
{
    if (current_function_return_type != TYPE_VOID)
        semantic_error("return", line);
}


/* Verifica return com expressao */
void check_value_return(ExprInfo expr)
{
    if (current_function_return_type == TYPE_VOID) {
        semantic_error("return", expr.line);
        return;
    }

    check_int_scalar(expr, "return");
}


/* Obtém as informacoes de uma variavel */
ExprInfo resolve_variable(const char *name, int line)
{
    ExprInfo result;

    result.type = TYPE_INT;
    result.is_array = 0;
    result.line = line;
    result.ast = create_named_node("Variavel: ", name, line);

    Symbol *symbol = lookup_visible_symbol(name);

    if (symbol == NULL || symbol->type == TYPE_FUNCTION) {
        semantic_error(name, line);
        return result;
    }

    result.type = symbol->type;
    result.is_array = symbol->is_array;

    return result;
}


/* Verifica acesso a um vetor */
ExprInfo resolve_array_access(
    const char *name,
    int line,
    ExprInfo index
)
{
    ExprInfo result;

    result.type = TYPE_INT;
    result.is_array = 0;
    result.line = line;

    result.ast = create_named_node("Acesso ao vetor: ", name, line);
    add_node(result.ast, index.ast);

    Symbol *symbol = lookup_visible_symbol(name);

    if (symbol == NULL || symbol->type == TYPE_FUNCTION) {
        semantic_error(name, line);
        return result;
    }

    if (!symbol->is_array)
        semantic_error(name, line);

    check_int_scalar(index, name);

    result.type = symbol->type;

    return result;
}


/* Cria uma expressao binaria */
ExprInfo create_binary_expression(
    const char *operator,
    ExprInfo left,
    ExprInfo right
)
{
    ExprInfo result;

    result.type = TYPE_INT;
    result.is_array = 0;
    result.line = left.line;

    result.ast = ast_create(operator, result.line);

    add_node(result.ast, left.ast);
    add_node(result.ast, right.ast);

    return result;
}


/* Verifica uma chamada de funcao */
ExprInfo check_function_call(
    const char *name,
    int line,
    ArgList args
)
{
    ExprInfo result;

    result.type = TYPE_INT;
    result.is_array = 0;
    result.line = line;

    result.ast = create_named_node("Chamada de funcao: ", name, line);
    add_node(result.ast, args.ast);

    /* Funcao predefinida input() */
    if (strcmp(name, "input") == 0) {
        if (args.count != 0)
            semantic_error(name, line);

        result.type = TYPE_INT;
        return result;
    }

    /* Funcao predefinida output() */
    if (strcmp(name, "output") == 0) {
        if (args.count != 1)
            semantic_error(name, line);

        if (args.count > 0)
            check_int_scalar(args.items[0], name);

        result.type = TYPE_VOID;
        return result;
    }

    /* Excecao prevista para main() */
    if (strcmp(name, "main") == 0) {
        if (args.count != 0)
            semantic_error(name, line);

        result.type = TYPE_VOID;
        return result;
    }

    Symbol *function = lookup_symbol(name, "global");

    if (function == NULL || function->type != TYPE_FUNCTION) {
        semantic_error(name, line);
        return result;
    }

    if (args.count != function->param_count)
        semantic_error(name, line);

    int limit = args.count;

    if (limit > function->param_count)
        limit = function->param_count;

    if (limit > MAX_PARAMS)
        limit = MAX_PARAMS;

    for (int i = 0; i < limit; i++) {
        if (args.items[i].type != function->param_types[i] ||
            args.items[i].is_array != function->param_is_array[i]) {
            semantic_error(name, line);
        }
    }

    result.type = function->return_type;

    return result;
}


#line 337 "parser.tab.c"

# ifndef YY_CAST
#  ifdef __cplusplus
#   define YY_CAST(Type, Val) static_cast<Type> (Val)
#   define YY_REINTERPRET_CAST(Type, Val) reinterpret_cast<Type> (Val)
#  else
#   define YY_CAST(Type, Val) ((Type) (Val))
#   define YY_REINTERPRET_CAST(Type, Val) ((Type) (Val))
#  endif
# endif
# ifndef YY_NULLPTR
#  if defined __cplusplus
#   if 201103L <= __cplusplus
#    define YY_NULLPTR nullptr
#   else
#    define YY_NULLPTR 0
#   endif
#  else
#   define YY_NULLPTR ((void*)0)
#  endif
# endif

#include "parser.tab.h"
/* Symbol kind.  */
enum yysymbol_kind_t
{
  YYSYMBOL_YYEMPTY = -2,
  YYSYMBOL_YYEOF = 0,                      /* FIM  */
  YYSYMBOL_YYerror = 1,                    /* error  */
  YYSYMBOL_YYUNDEF = 2,                    /* "invalid token"  */
  YYSYMBOL_IF = 3,                         /* IF  */
  YYSYMBOL_ELSE = 4,                       /* ELSE  */
  YYSYMBOL_INT = 5,                        /* INT  */
  YYSYMBOL_RET = 6,                        /* RET  */
  YYSYMBOL_VOID = 7,                       /* VOID  */
  YYSYMBOL_WHILE = 8,                      /* WHILE  */
  YYSYMBOL_ID = 9,                         /* ID  */
  YYSYMBOL_NUM = 10,                       /* NUM  */
  YYSYMBOL_SUM = 11,                       /* SUM  */
  YYSYMBOL_MINUS = 12,                     /* MINUS  */
  YYSYMBOL_MULT = 13,                      /* MULT  */
  YYSYMBOL_DIV = 14,                       /* DIV  */
  YYSYMBOL_MINOR = 15,                     /* MINOR  */
  YYSYMBOL_MINE = 16,                      /* MINE  */
  YYSYMBOL_MAJOR = 17,                     /* MAJOR  */
  YYSYMBOL_MAJE = 18,                      /* MAJE  */
  YYSYMBOL_EQUAL = 19,                     /* EQUAL  */
  YYSYMBOL_DIFF = 20,                      /* DIFF  */
  YYSYMBOL_ATR = 21,                       /* ATR  */
  YYSYMBOL_EOL = 22,                       /* EOL  */
  YYSYMBOL_COMMA = 23,                     /* COMMA  */
  YYSYMBOL_OPENCOL = 24,                   /* OPENCOL  */
  YYSYMBOL_CLOSECOL = 25,                  /* CLOSECOL  */
  YYSYMBOL_OPENKEY = 26,                   /* OPENKEY  */
  YYSYMBOL_CLOSEKEY = 27,                  /* CLOSEKEY  */
  YYSYMBOL_OPENPAR = 28,                   /* OPENPAR  */
  YYSYMBOL_CLOSEPAR = 29,                  /* CLOSEPAR  */
  YYSYMBOL_ERR = 30,                       /* ERR  */
  YYSYMBOL_LOWER_THAN_ELSE = 31,           /* LOWER_THAN_ELSE  */
  YYSYMBOL_YYACCEPT = 32,                  /* $accept  */
  YYSYMBOL_programa = 33,                  /* programa  */
  YYSYMBOL_declaracao_lista = 34,          /* declaracao_lista  */
  YYSYMBOL_declaracao = 35,                /* declaracao  */
  YYSYMBOL_var_declaracao = 36,            /* var_declaracao  */
  YYSYMBOL_tipo_especificador = 37,        /* tipo_especificador  */
  YYSYMBOL_fun_declaracao = 38,            /* fun_declaracao  */
  YYSYMBOL_39_1 = 39,                      /* @1  */
  YYSYMBOL_params = 40,                    /* params  */
  YYSYMBOL_param_lista = 41,               /* param_lista  */
  YYSYMBOL_param = 42,                     /* param  */
  YYSYMBOL_composto_decl = 43,             /* composto_decl  */
  YYSYMBOL_local_declaracoes = 44,         /* local_declaracoes  */
  YYSYMBOL_statement_lista = 45,           /* statement_lista  */
  YYSYMBOL_statement = 46,                 /* statement  */
  YYSYMBOL_expressao_decl = 47,            /* expressao_decl  */
  YYSYMBOL_selecao_decl = 48,              /* selecao_decl  */
  YYSYMBOL_iteracao_decl = 49,             /* iteracao_decl  */
  YYSYMBOL_retorno_decl = 50,              /* retorno_decl  */
  YYSYMBOL_expressao = 51,                 /* expressao  */
  YYSYMBOL_var = 52,                       /* var  */
  YYSYMBOL_simples_expressao = 53,         /* simples_expressao  */
  YYSYMBOL_relacional = 54,                /* relacional  */
  YYSYMBOL_soma_expressao = 55,            /* soma_expressao  */
  YYSYMBOL_soma = 56,                      /* soma  */
  YYSYMBOL_termo = 57,                     /* termo  */
  YYSYMBOL_mult = 58,                      /* mult  */
  YYSYMBOL_fator = 59,                     /* fator  */
  YYSYMBOL_ativacao = 60,                  /* ativacao  */
  YYSYMBOL_args = 61,                      /* args  */
  YYSYMBOL_arg_lista = 62                  /* arg_lista  */
};
typedef enum yysymbol_kind_t yysymbol_kind_t;




#ifdef short
# undef short
#endif

/* On compilers that do not define __PTRDIFF_MAX__ etc., make sure
   <limits.h> and (if available) <stdint.h> are included
   so that the code can choose integer types of a good width.  */

#ifndef __PTRDIFF_MAX__
# include <limits.h> /* INFRINGES ON USER NAME SPACE */
# if defined __STDC_VERSION__ && 199901 <= __STDC_VERSION__
#  include <stdint.h> /* INFRINGES ON USER NAME SPACE */
#  define YY_STDINT_H
# endif
#endif

/* Narrow types that promote to a signed type and that can represent a
   signed or unsigned integer of at least N bits.  In tables they can
   save space and decrease cache pressure.  Promoting to a signed type
   helps avoid bugs in integer arithmetic.  */

#ifdef __INT_LEAST8_MAX__
typedef __INT_LEAST8_TYPE__ yytype_int8;
#elif defined YY_STDINT_H
typedef int_least8_t yytype_int8;
#else
typedef signed char yytype_int8;
#endif

#ifdef __INT_LEAST16_MAX__
typedef __INT_LEAST16_TYPE__ yytype_int16;
#elif defined YY_STDINT_H
typedef int_least16_t yytype_int16;
#else
typedef short yytype_int16;
#endif

/* Work around bug in HP-UX 11.23, which defines these macros
   incorrectly for preprocessor constants.  This workaround can likely
   be removed in 2023, as HPE has promised support for HP-UX 11.23
   (aka HP-UX 11i v2) only through the end of 2022; see Table 2 of
   <https://h20195.www2.hpe.com/V2/getpdf.aspx/4AA4-7673ENW.pdf>.  */
#ifdef __hpux
# undef UINT_LEAST8_MAX
# undef UINT_LEAST16_MAX
# define UINT_LEAST8_MAX 255
# define UINT_LEAST16_MAX 65535
#endif

#if defined __UINT_LEAST8_MAX__ && __UINT_LEAST8_MAX__ <= __INT_MAX__
typedef __UINT_LEAST8_TYPE__ yytype_uint8;
#elif (!defined __UINT_LEAST8_MAX__ && defined YY_STDINT_H \
       && UINT_LEAST8_MAX <= INT_MAX)
typedef uint_least8_t yytype_uint8;
#elif !defined __UINT_LEAST8_MAX__ && UCHAR_MAX <= INT_MAX
typedef unsigned char yytype_uint8;
#else
typedef short yytype_uint8;
#endif

#if defined __UINT_LEAST16_MAX__ && __UINT_LEAST16_MAX__ <= __INT_MAX__
typedef __UINT_LEAST16_TYPE__ yytype_uint16;
#elif (!defined __UINT_LEAST16_MAX__ && defined YY_STDINT_H \
       && UINT_LEAST16_MAX <= INT_MAX)
typedef uint_least16_t yytype_uint16;
#elif !defined __UINT_LEAST16_MAX__ && USHRT_MAX <= INT_MAX
typedef unsigned short yytype_uint16;
#else
typedef int yytype_uint16;
#endif

#ifndef YYPTRDIFF_T
# if defined __PTRDIFF_TYPE__ && defined __PTRDIFF_MAX__
#  define YYPTRDIFF_T __PTRDIFF_TYPE__
#  define YYPTRDIFF_MAXIMUM __PTRDIFF_MAX__
# elif defined PTRDIFF_MAX
#  ifndef ptrdiff_t
#   include <stddef.h> /* INFRINGES ON USER NAME SPACE */
#  endif
#  define YYPTRDIFF_T ptrdiff_t
#  define YYPTRDIFF_MAXIMUM PTRDIFF_MAX
# else
#  define YYPTRDIFF_T long
#  define YYPTRDIFF_MAXIMUM LONG_MAX
# endif
#endif

#ifndef YYSIZE_T
# ifdef __SIZE_TYPE__
#  define YYSIZE_T __SIZE_TYPE__
# elif defined size_t
#  define YYSIZE_T size_t
# elif defined __STDC_VERSION__ && 199901 <= __STDC_VERSION__
#  include <stddef.h> /* INFRINGES ON USER NAME SPACE */
#  define YYSIZE_T size_t
# else
#  define YYSIZE_T unsigned
# endif
#endif

#define YYSIZE_MAXIMUM                                  \
  YY_CAST (YYPTRDIFF_T,                                 \
           (YYPTRDIFF_MAXIMUM < YY_CAST (YYSIZE_T, -1)  \
            ? YYPTRDIFF_MAXIMUM                         \
            : YY_CAST (YYSIZE_T, -1)))

#define YYSIZEOF(X) YY_CAST (YYPTRDIFF_T, sizeof (X))


/* Stored state numbers (used for stacks). */
typedef yytype_int8 yy_state_t;

/* State numbers in computations.  */
typedef int yy_state_fast_t;

#ifndef YY_
# if defined YYENABLE_NLS && YYENABLE_NLS
#  if ENABLE_NLS
#   include <libintl.h> /* INFRINGES ON USER NAME SPACE */
#   define YY_(Msgid) dgettext ("bison-runtime", Msgid)
#  endif
# endif
# ifndef YY_
#  define YY_(Msgid) Msgid
# endif
#endif


#ifndef YY_ATTRIBUTE_PURE
# if defined __GNUC__ && 2 < __GNUC__ + (96 <= __GNUC_MINOR__)
#  define YY_ATTRIBUTE_PURE __attribute__ ((__pure__))
# else
#  define YY_ATTRIBUTE_PURE
# endif
#endif

#ifndef YY_ATTRIBUTE_UNUSED
# if defined __GNUC__ && 2 < __GNUC__ + (7 <= __GNUC_MINOR__)
#  define YY_ATTRIBUTE_UNUSED __attribute__ ((__unused__))
# else
#  define YY_ATTRIBUTE_UNUSED
# endif
#endif

/* Suppress unused-variable warnings by "using" E.  */
#if ! defined lint || defined __GNUC__
# define YY_USE(E) ((void) (E))
#else
# define YY_USE(E) /* empty */
#endif

/* Suppress an incorrect diagnostic about yylval being uninitialized.  */
#if defined __GNUC__ && ! defined __ICC && 406 <= __GNUC__ * 100 + __GNUC_MINOR__
# if __GNUC__ * 100 + __GNUC_MINOR__ < 407
#  define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN                           \
    _Pragma ("GCC diagnostic push")                                     \
    _Pragma ("GCC diagnostic ignored \"-Wuninitialized\"")
# else
#  define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN                           \
    _Pragma ("GCC diagnostic push")                                     \
    _Pragma ("GCC diagnostic ignored \"-Wuninitialized\"")              \
    _Pragma ("GCC diagnostic ignored \"-Wmaybe-uninitialized\"")
# endif
# define YY_IGNORE_MAYBE_UNINITIALIZED_END      \
    _Pragma ("GCC diagnostic pop")
#else
# define YY_INITIAL_VALUE(Value) Value
#endif
#ifndef YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
# define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
# define YY_IGNORE_MAYBE_UNINITIALIZED_END
#endif
#ifndef YY_INITIAL_VALUE
# define YY_INITIAL_VALUE(Value) /* Nothing. */
#endif

#if defined __cplusplus && defined __GNUC__ && ! defined __ICC && 6 <= __GNUC__
# define YY_IGNORE_USELESS_CAST_BEGIN                          \
    _Pragma ("GCC diagnostic push")                            \
    _Pragma ("GCC diagnostic ignored \"-Wuseless-cast\"")
# define YY_IGNORE_USELESS_CAST_END            \
    _Pragma ("GCC diagnostic pop")
#endif
#ifndef YY_IGNORE_USELESS_CAST_BEGIN
# define YY_IGNORE_USELESS_CAST_BEGIN
# define YY_IGNORE_USELESS_CAST_END
#endif


#define YY_ASSERT(E) ((void) (0 && (E)))

#if !defined yyoverflow

/* The parser invokes alloca or malloc; define the necessary symbols.  */

# ifdef YYSTACK_USE_ALLOCA
#  if YYSTACK_USE_ALLOCA
#   ifdef __GNUC__
#    define YYSTACK_ALLOC __builtin_alloca
#   elif defined __BUILTIN_VA_ARG_INCR
#    include <alloca.h> /* INFRINGES ON USER NAME SPACE */
#   elif defined _AIX
#    define YYSTACK_ALLOC __alloca
#   elif defined _MSC_VER
#    include <malloc.h> /* INFRINGES ON USER NAME SPACE */
#    define alloca _alloca
#   else
#    define YYSTACK_ALLOC alloca
#    if ! defined _ALLOCA_H && ! defined EXIT_SUCCESS
#     include <stdlib.h> /* INFRINGES ON USER NAME SPACE */
      /* Use EXIT_SUCCESS as a witness for stdlib.h.  */
#     ifndef EXIT_SUCCESS
#      define EXIT_SUCCESS 0
#     endif
#    endif
#   endif
#  endif
# endif

# ifdef YYSTACK_ALLOC
   /* Pacify GCC's 'empty if-body' warning.  */
#  define YYSTACK_FREE(Ptr) do { /* empty */; } while (0)
#  ifndef YYSTACK_ALLOC_MAXIMUM
    /* The OS might guarantee only one guard page at the bottom of the stack,
       and a page size can be as small as 4096 bytes.  So we cannot safely
       invoke alloca (N) if N exceeds 4096.  Use a slightly smaller number
       to allow for a few compiler-allocated temporary stack slots.  */
#   define YYSTACK_ALLOC_MAXIMUM 4032 /* reasonable circa 2006 */
#  endif
# else
#  define YYSTACK_ALLOC YYMALLOC
#  define YYSTACK_FREE YYFREE
#  ifndef YYSTACK_ALLOC_MAXIMUM
#   define YYSTACK_ALLOC_MAXIMUM YYSIZE_MAXIMUM
#  endif
#  if (defined __cplusplus && ! defined EXIT_SUCCESS \
       && ! ((defined YYMALLOC || defined malloc) \
             && (defined YYFREE || defined free)))
#   include <stdlib.h> /* INFRINGES ON USER NAME SPACE */
#   ifndef EXIT_SUCCESS
#    define EXIT_SUCCESS 0
#   endif
#  endif
#  ifndef YYMALLOC
#   define YYMALLOC malloc
#   if ! defined malloc && ! defined EXIT_SUCCESS
void *malloc (YYSIZE_T); /* INFRINGES ON USER NAME SPACE */
#   endif
#  endif
#  ifndef YYFREE
#   define YYFREE free
#   if ! defined free && ! defined EXIT_SUCCESS
void free (void *); /* INFRINGES ON USER NAME SPACE */
#   endif
#  endif
# endif
#endif /* !defined yyoverflow */

#if (! defined yyoverflow \
     && (! defined __cplusplus \
         || (defined YYSTYPE_IS_TRIVIAL && YYSTYPE_IS_TRIVIAL)))

/* A type that is properly aligned for any stack member.  */
union yyalloc
{
  yy_state_t yyss_alloc;
  YYSTYPE yyvs_alloc;
};

/* The size of the maximum gap between one aligned stack and the next.  */
# define YYSTACK_GAP_MAXIMUM (YYSIZEOF (union yyalloc) - 1)

/* The size of an array large to enough to hold all stacks, each with
   N elements.  */
# define YYSTACK_BYTES(N) \
     ((N) * (YYSIZEOF (yy_state_t) + YYSIZEOF (YYSTYPE)) \
      + YYSTACK_GAP_MAXIMUM)

# define YYCOPY_NEEDED 1

/* Relocate STACK from its old location to the new one.  The
   local variables YYSIZE and YYSTACKSIZE give the old and new number of
   elements in the stack, and YYPTR gives the new location of the
   stack.  Advance YYPTR to a properly aligned location for the next
   stack.  */
# define YYSTACK_RELOCATE(Stack_alloc, Stack)                           \
    do                                                                  \
      {                                                                 \
        YYPTRDIFF_T yynewbytes;                                         \
        YYCOPY (&yyptr->Stack_alloc, Stack, yysize);                    \
        Stack = &yyptr->Stack_alloc;                                    \
        yynewbytes = yystacksize * YYSIZEOF (*Stack) + YYSTACK_GAP_MAXIMUM; \
        yyptr += yynewbytes / YYSIZEOF (*yyptr);                        \
      }                                                                 \
    while (0)

#endif

#if defined YYCOPY_NEEDED && YYCOPY_NEEDED
/* Copy COUNT objects from SRC to DST.  The source and destination do
   not overlap.  */
# ifndef YYCOPY
#  if defined __GNUC__ && 1 < __GNUC__
#   define YYCOPY(Dst, Src, Count) \
      __builtin_memcpy (Dst, Src, YY_CAST (YYSIZE_T, (Count)) * sizeof (*(Src)))
#  else
#   define YYCOPY(Dst, Src, Count)              \
      do                                        \
        {                                       \
          YYPTRDIFF_T yyi;                      \
          for (yyi = 0; yyi < (Count); yyi++)   \
            (Dst)[yyi] = (Src)[yyi];            \
        }                                       \
      while (0)
#  endif
# endif
#endif /* !YYCOPY_NEEDED */

/* YYFINAL -- State number of the termination state.  */
#define YYFINAL  9
/* YYLAST -- Last index in YYTABLE.  */
#define YYLAST   94

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  32
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  31
/* YYNRULES -- Number of rules.  */
#define YYNRULES  64
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  103

/* YYMAXUTOK -- Last valid token kind.  */
#define YYMAXUTOK   286


/* YYTRANSLATE(TOKEN-NUM) -- Symbol number corresponding to TOKEN-NUM
   as returned by yylex, with out-of-bounds checking.  */
#define YYTRANSLATE(YYX)                                \
  (0 <= (YYX) && (YYX) <= YYMAXUTOK                     \
   ? YY_CAST (yysymbol_kind_t, yytranslate[YYX])        \
   : YYSYMBOL_YYUNDEF)

/* YYTRANSLATE[TOKEN-NUM] -- Symbol number corresponding to TOKEN-NUM
   as returned by yylex.  */
static const yytype_int8 yytranslate[] =
{
       0,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     1,     2,     3,     4,
       5,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31
};

#if YYDEBUG
/* YYRLINE[YYN] -- Source line where rule number YYN was defined.  */
static const yytype_int16 yyrline[] =
{
       0,   340,   340,   349,   354,   363,   367,   375,   396,   429,
     433,   442,   441,   505,   509,   517,   522,   531,   558,   589,
     602,   608,   615,   633,   641,   645,   649,   653,   657,   665,
     672,   681,   693,   714,   730,   737,   751,   765,   773,   778,
     787,   794,   802,   803,   804,   805,   806,   807,   812,   819,
     827,   828,   833,   840,   848,   849,   854,   858,   862,   866,
     883,   892,   897,   905,   916
};
#endif

/** Accessing symbol of state STATE.  */
#define YY_ACCESSING_SYMBOL(State) YY_CAST (yysymbol_kind_t, yystos[State])

#if YYDEBUG || 0
/* The user-facing name of the symbol whose (internal) number is
   YYSYMBOL.  No bounds checking.  */
static const char *yysymbol_name (yysymbol_kind_t yysymbol) YY_ATTRIBUTE_UNUSED;

/* YYTNAME[SYMBOL-NUM] -- String name of the symbol SYMBOL-NUM.
   First, the terminals, then, starting at YYNTOKENS, nonterminals.  */
static const char *const yytname[] =
{
  "FIM", "error", "\"invalid token\"", "IF", "ELSE", "INT", "RET", "VOID",
  "WHILE", "ID", "NUM", "SUM", "MINUS", "MULT", "DIV", "MINOR", "MINE",
  "MAJOR", "MAJE", "EQUAL", "DIFF", "ATR", "EOL", "COMMA", "OPENCOL",
  "CLOSECOL", "OPENKEY", "CLOSEKEY", "OPENPAR", "CLOSEPAR", "ERR",
  "LOWER_THAN_ELSE", "$accept", "programa", "declaracao_lista",
  "declaracao", "var_declaracao", "tipo_especificador", "fun_declaracao",
  "@1", "params", "param_lista", "param", "composto_decl",
  "local_declaracoes", "statement_lista", "statement", "expressao_decl",
  "selecao_decl", "iteracao_decl", "retorno_decl", "expressao", "var",
  "simples_expressao", "relacional", "soma_expressao", "soma", "termo",
  "mult", "fator", "ativacao", "args", "arg_lista", YY_NULLPTR
};

static const char *
yysymbol_name (yysymbol_kind_t yysymbol)
{
  return yytname[yysymbol];
}
#endif

#define YYPACT_NINF (-85)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-15)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int8 yypact[] =
{
      14,   -85,   -85,     7,    14,   -85,   -85,    17,   -85,   -85,
     -85,   -21,   -85,    22,    15,     8,    39,    26,    41,    42,
      43,    32,   -85,   -85,    31,    47,    14,    46,   -85,   -85,
     -85,   -85,    14,   -85,    65,     5,   -21,    48,    -6,    50,
      21,   -85,   -85,   -85,    30,   -85,   -85,   -85,   -85,   -85,
     -85,    53,    56,   -85,    49,    40,   -85,   -85,    30,   -85,
      57,    30,    30,    30,    52,   -85,    30,   -85,   -85,   -85,
     -85,   -85,   -85,   -85,   -85,    30,    30,   -85,   -85,    30,
      54,   -85,    55,    58,   -85,    59,    63,   -85,   -85,   -85,
      51,    40,   -85,    28,    28,   -85,   -85,    30,    76,   -85,
     -85,    28,   -85
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_int8 yydefact[] =
{
       0,     9,    10,     0,     2,     4,     5,     0,     6,     1,
       3,    11,     7,     0,     0,     0,     0,     0,    10,     0,
       0,    13,    16,     8,    17,     0,     0,     0,    21,    12,
      15,    18,    23,    20,     0,     0,     0,     0,     0,     0,
      38,    59,    30,    19,     0,    25,    22,    24,    26,    27,
      28,     0,    57,    37,    41,    49,    53,    58,     0,    34,
       0,     0,     0,    62,     0,    29,     0,    50,    51,    43,
      42,    45,    44,    46,    47,     0,     0,    54,    55,     0,
       0,    35,     0,     0,    64,     0,    61,    56,    36,    57,
      40,    48,    52,     0,     0,    39,    60,     0,    31,    33,
      63,     0,    32
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int8 yypgoto[] =
{
     -85,   -85,   -85,    78,    60,   -14,   -85,   -85,   -85,   -85,
      61,    64,   -85,   -85,   -84,   -85,   -85,   -85,   -85,   -38,
     -34,   -85,   -85,    16,   -85,    18,   -85,    11,   -85,   -85,
     -85
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_int8 yydefgoto[] =
{
       0,     3,     4,     5,     6,     7,     8,    14,    20,    21,
      22,    45,    32,    35,    46,    47,    48,    49,    50,    51,
      52,    53,    75,    54,    76,    55,    79,    56,    57,    85,
      86
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int8 yytable[] =
{
      60,    12,    19,    40,    41,    13,    64,     9,    37,    98,
      99,    38,    19,    39,    40,    41,    59,   102,    34,     1,
      80,     2,    44,    82,    83,    84,    11,    42,    88,    28,
      43,    37,    15,    44,    38,    17,    39,    40,    41,    40,
      41,    89,    89,    16,     1,    89,    18,    62,    23,    63,
      42,    24,    28,    77,    78,    26,    44,    27,    44,   100,
      67,    68,    67,    68,    69,    70,    71,    72,    73,    74,
     -14,    28,    25,    31,    36,    65,    58,    66,    61,    81,
     101,    87,    10,    93,    94,    95,    97,    30,    96,    29,
      92,    90,    33,     0,    91
};

static const yytype_int8 yycheck[] =
{
      38,    22,    16,     9,    10,    26,    44,     0,     3,    93,
      94,     6,    26,     8,     9,    10,    22,   101,    32,     5,
      58,     7,    28,    61,    62,    63,     9,    22,    66,    24,
      25,     3,    10,    28,     6,    27,     8,     9,    10,     9,
      10,    75,    76,    28,     5,    79,     7,    26,    22,    28,
      22,     9,    24,    13,    14,    23,    28,    26,    28,    97,
      11,    12,    11,    12,    15,    16,    17,    18,    19,    20,
      29,    24,    29,    27,     9,    22,    28,    21,    28,    22,
       4,    29,     4,    29,    29,    27,    23,    26,    29,    25,
      79,    75,    32,    -1,    76
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_int8 yystos[] =
{
       0,     5,     7,    33,    34,    35,    36,    37,    38,     0,
      35,     9,    22,    26,    39,    10,    28,    27,     7,    37,
      40,    41,    42,    22,     9,    29,    23,    26,    24,    43,
      42,    27,    44,    36,    37,    45,     9,     3,     6,     8,
       9,    10,    22,    25,    28,    43,    46,    47,    48,    49,
      50,    51,    52,    53,    55,    57,    59,    60,    28,    22,
      51,    28,    26,    28,    51,    22,    21,    11,    12,    15,
      16,    17,    18,    19,    20,    54,    56,    13,    14,    58,
      51,    22,    51,    51,    51,    61,    62,    29,    51,    52,
      55,    57,    59,    29,    29,    27,    29,    23,    46,    46,
      51,     4,    46
};

/* YYR1[RULE-NUM] -- Symbol kind of the left-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr1[] =
{
       0,    32,    33,    34,    34,    35,    35,    36,    36,    37,
      37,    39,    38,    40,    40,    41,    41,    42,    42,    43,
      44,    44,    45,    45,    46,    46,    46,    46,    46,    47,
      47,    48,    48,    49,    50,    50,    51,    51,    52,    52,
      53,    53,    54,    54,    54,    54,    54,    54,    55,    55,
      56,    56,    57,    57,    58,    58,    59,    59,    59,    59,
      60,    61,    61,    62,    62
};

/* YYR2[RULE-NUM] -- Number of symbols on the right-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr2[] =
{
       0,     2,     1,     2,     1,     1,     1,     3,     6,     1,
       1,     0,     7,     1,     1,     3,     1,     2,     4,     4,
       2,     0,     2,     0,     1,     1,     1,     1,     1,     2,
       1,     5,     7,     5,     2,     3,     3,     1,     1,     4,
       3,     1,     1,     1,     1,     1,     1,     1,     3,     1,
       1,     1,     3,     1,     1,     1,     3,     1,     1,     1,
       4,     1,     0,     3,     1
};


enum { YYENOMEM = -2 };

#define yyerrok         (yyerrstatus = 0)
#define yyclearin       (yychar = YYEMPTY)

#define YYACCEPT        goto yyacceptlab
#define YYABORT         goto yyabortlab
#define YYERROR         goto yyerrorlab
#define YYNOMEM         goto yyexhaustedlab


#define YYRECOVERING()  (!!yyerrstatus)

#define YYBACKUP(Token, Value)                                    \
  do                                                              \
    if (yychar == YYEMPTY)                                        \
      {                                                           \
        yychar = (Token);                                         \
        yylval = (Value);                                         \
        YYPOPSTACK (yylen);                                       \
        yystate = *yyssp;                                         \
        goto yybackup;                                            \
      }                                                           \
    else                                                          \
      {                                                           \
        yyerror (YY_("syntax error: cannot back up")); \
        YYERROR;                                                  \
      }                                                           \
  while (0)

/* Backward compatibility with an undocumented macro.
   Use YYerror or YYUNDEF. */
#define YYERRCODE YYUNDEF


/* Enable debugging if requested.  */
#if YYDEBUG

# ifndef YYFPRINTF
#  include <stdio.h> /* INFRINGES ON USER NAME SPACE */
#  define YYFPRINTF fprintf
# endif

# define YYDPRINTF(Args)                        \
do {                                            \
  if (yydebug)                                  \
    YYFPRINTF Args;                             \
} while (0)




# define YY_SYMBOL_PRINT(Title, Kind, Value, Location)                    \
do {                                                                      \
  if (yydebug)                                                            \
    {                                                                     \
      YYFPRINTF (stderr, "%s ", Title);                                   \
      yy_symbol_print (stderr,                                            \
                  Kind, Value); \
      YYFPRINTF (stderr, "\n");                                           \
    }                                                                     \
} while (0)


/*-----------------------------------.
| Print this symbol's value on YYO.  |
`-----------------------------------*/

static void
yy_symbol_value_print (FILE *yyo,
                       yysymbol_kind_t yykind, YYSTYPE const * const yyvaluep)
{
  FILE *yyoutput = yyo;
  YY_USE (yyoutput);
  if (!yyvaluep)
    return;
  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  YY_USE (yykind);
  YY_IGNORE_MAYBE_UNINITIALIZED_END
}


/*---------------------------.
| Print this symbol on YYO.  |
`---------------------------*/

static void
yy_symbol_print (FILE *yyo,
                 yysymbol_kind_t yykind, YYSTYPE const * const yyvaluep)
{
  YYFPRINTF (yyo, "%s %s (",
             yykind < YYNTOKENS ? "token" : "nterm", yysymbol_name (yykind));

  yy_symbol_value_print (yyo, yykind, yyvaluep);
  YYFPRINTF (yyo, ")");
}

/*------------------------------------------------------------------.
| yy_stack_print -- Print the state stack from its BOTTOM up to its |
| TOP (included).                                                   |
`------------------------------------------------------------------*/

static void
yy_stack_print (yy_state_t *yybottom, yy_state_t *yytop)
{
  YYFPRINTF (stderr, "Stack now");
  for (; yybottom <= yytop; yybottom++)
    {
      int yybot = *yybottom;
      YYFPRINTF (stderr, " %d", yybot);
    }
  YYFPRINTF (stderr, "\n");
}

# define YY_STACK_PRINT(Bottom, Top)                            \
do {                                                            \
  if (yydebug)                                                  \
    yy_stack_print ((Bottom), (Top));                           \
} while (0)


/*------------------------------------------------.
| Report that the YYRULE is going to be reduced.  |
`------------------------------------------------*/

static void
yy_reduce_print (yy_state_t *yyssp, YYSTYPE *yyvsp,
                 int yyrule)
{
  int yylno = yyrline[yyrule];
  int yynrhs = yyr2[yyrule];
  int yyi;
  YYFPRINTF (stderr, "Reducing stack by rule %d (line %d):\n",
             yyrule - 1, yylno);
  /* The symbols being reduced.  */
  for (yyi = 0; yyi < yynrhs; yyi++)
    {
      YYFPRINTF (stderr, "   $%d = ", yyi + 1);
      yy_symbol_print (stderr,
                       YY_ACCESSING_SYMBOL (+yyssp[yyi + 1 - yynrhs]),
                       &yyvsp[(yyi + 1) - (yynrhs)]);
      YYFPRINTF (stderr, "\n");
    }
}

# define YY_REDUCE_PRINT(Rule)          \
do {                                    \
  if (yydebug)                          \
    yy_reduce_print (yyssp, yyvsp, Rule); \
} while (0)

/* Nonzero means print parse trace.  It is left uninitialized so that
   multiple parsers can coexist.  */
int yydebug;
#else /* !YYDEBUG */
# define YYDPRINTF(Args) ((void) 0)
# define YY_SYMBOL_PRINT(Title, Kind, Value, Location)
# define YY_STACK_PRINT(Bottom, Top)
# define YY_REDUCE_PRINT(Rule)
#endif /* !YYDEBUG */


/* YYINITDEPTH -- initial size of the parser's stacks.  */
#ifndef YYINITDEPTH
# define YYINITDEPTH 200
#endif

/* YYMAXDEPTH -- maximum size the stacks can grow to (effective only
   if the built-in stack extension method is used).

   Do not make this value too large; the results are undefined if
   YYSTACK_ALLOC_MAXIMUM < YYSTACK_BYTES (YYMAXDEPTH)
   evaluated with infinite-precision integer arithmetic.  */

#ifndef YYMAXDEPTH
# define YYMAXDEPTH 10000
#endif






/*-----------------------------------------------.
| Release the memory associated to this symbol.  |
`-----------------------------------------------*/

static void
yydestruct (const char *yymsg,
            yysymbol_kind_t yykind, YYSTYPE *yyvaluep)
{
  YY_USE (yyvaluep);
  if (!yymsg)
    yymsg = "Deleting";
  YY_SYMBOL_PRINT (yymsg, yykind, yyvaluep, yylocationp);

  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  YY_USE (yykind);
  YY_IGNORE_MAYBE_UNINITIALIZED_END
}


/* Lookahead token kind.  */
int yychar;

/* The semantic value of the lookahead symbol.  */
YYSTYPE yylval;
/* Number of syntax errors so far.  */
int yynerrs;




/*----------.
| yyparse.  |
`----------*/

int
yyparse (void)
{
    yy_state_fast_t yystate = 0;
    /* Number of tokens to shift before error messages enabled.  */
    int yyerrstatus = 0;

    /* Refer to the stacks through separate pointers, to allow yyoverflow
       to reallocate them elsewhere.  */

    /* Their size.  */
    YYPTRDIFF_T yystacksize = YYINITDEPTH;

    /* The state stack: array, bottom, top.  */
    yy_state_t yyssa[YYINITDEPTH];
    yy_state_t *yyss = yyssa;
    yy_state_t *yyssp = yyss;

    /* The semantic value stack: array, bottom, top.  */
    YYSTYPE yyvsa[YYINITDEPTH];
    YYSTYPE *yyvs = yyvsa;
    YYSTYPE *yyvsp = yyvs;

  int yyn;
  /* The return value of yyparse.  */
  int yyresult;
  /* Lookahead symbol kind.  */
  yysymbol_kind_t yytoken = YYSYMBOL_YYEMPTY;
  /* The variables used to return semantic value and location from the
     action routines.  */
  YYSTYPE yyval;



#define YYPOPSTACK(N)   (yyvsp -= (N), yyssp -= (N))

  /* The number of symbols on the RHS of the reduced rule.
     Keep to zero when no symbol should be popped.  */
  int yylen = 0;

  YYDPRINTF ((stderr, "Starting parse\n"));

  yychar = YYEMPTY; /* Cause a token to be read.  */

  goto yysetstate;


/*------------------------------------------------------------.
| yynewstate -- push a new state, which is found in yystate.  |
`------------------------------------------------------------*/
yynewstate:
  /* In all cases, when you get here, the value and location stacks
     have just been pushed.  So pushing a state here evens the stacks.  */
  yyssp++;


/*--------------------------------------------------------------------.
| yysetstate -- set current state (the top of the stack) to yystate.  |
`--------------------------------------------------------------------*/
yysetstate:
  YYDPRINTF ((stderr, "Entering state %d\n", yystate));
  YY_ASSERT (0 <= yystate && yystate < YYNSTATES);
  YY_IGNORE_USELESS_CAST_BEGIN
  *yyssp = YY_CAST (yy_state_t, yystate);
  YY_IGNORE_USELESS_CAST_END
  YY_STACK_PRINT (yyss, yyssp);

  if (yyss + yystacksize - 1 <= yyssp)
#if !defined yyoverflow && !defined YYSTACK_RELOCATE
    YYNOMEM;
#else
    {
      /* Get the current used size of the three stacks, in elements.  */
      YYPTRDIFF_T yysize = yyssp - yyss + 1;

# if defined yyoverflow
      {
        /* Give user a chance to reallocate the stack.  Use copies of
           these so that the &'s don't force the real ones into
           memory.  */
        yy_state_t *yyss1 = yyss;
        YYSTYPE *yyvs1 = yyvs;

        /* Each stack pointer address is followed by the size of the
           data in use in that stack, in bytes.  This used to be a
           conditional around just the two extra args, but that might
           be undefined if yyoverflow is a macro.  */
        yyoverflow (YY_("memory exhausted"),
                    &yyss1, yysize * YYSIZEOF (*yyssp),
                    &yyvs1, yysize * YYSIZEOF (*yyvsp),
                    &yystacksize);
        yyss = yyss1;
        yyvs = yyvs1;
      }
# else /* defined YYSTACK_RELOCATE */
      /* Extend the stack our own way.  */
      if (YYMAXDEPTH <= yystacksize)
        YYNOMEM;
      yystacksize *= 2;
      if (YYMAXDEPTH < yystacksize)
        yystacksize = YYMAXDEPTH;

      {
        yy_state_t *yyss1 = yyss;
        union yyalloc *yyptr =
          YY_CAST (union yyalloc *,
                   YYSTACK_ALLOC (YY_CAST (YYSIZE_T, YYSTACK_BYTES (yystacksize))));
        if (! yyptr)
          YYNOMEM;
        YYSTACK_RELOCATE (yyss_alloc, yyss);
        YYSTACK_RELOCATE (yyvs_alloc, yyvs);
#  undef YYSTACK_RELOCATE
        if (yyss1 != yyssa)
          YYSTACK_FREE (yyss1);
      }
# endif

      yyssp = yyss + yysize - 1;
      yyvsp = yyvs + yysize - 1;

      YY_IGNORE_USELESS_CAST_BEGIN
      YYDPRINTF ((stderr, "Stack size increased to %ld\n",
                  YY_CAST (long, yystacksize)));
      YY_IGNORE_USELESS_CAST_END

      if (yyss + yystacksize - 1 <= yyssp)
        YYABORT;
    }
#endif /* !defined yyoverflow && !defined YYSTACK_RELOCATE */


  if (yystate == YYFINAL)
    YYACCEPT;

  goto yybackup;


/*-----------.
| yybackup.  |
`-----------*/
yybackup:
  /* Do appropriate processing given the current state.  Read a
     lookahead token if we need one and don't already have one.  */

  /* First try to decide what to do without reference to lookahead token.  */
  yyn = yypact[yystate];
  if (yypact_value_is_default (yyn))
    goto yydefault;

  /* Not known => get a lookahead token if don't already have one.  */

  /* YYCHAR is either empty, or end-of-input, or a valid lookahead.  */
  if (yychar == YYEMPTY)
    {
      YYDPRINTF ((stderr, "Reading a token\n"));
      yychar = yylex ();
    }

  if (yychar <= FIM)
    {
      yychar = FIM;
      yytoken = YYSYMBOL_YYEOF;
      YYDPRINTF ((stderr, "Now at end of input.\n"));
    }
  else if (yychar == YYerror)
    {
      /* The scanner already issued an error message, process directly
         to error recovery.  But do not keep the error token as
         lookahead, it is too special and may lead us to an endless
         loop in error recovery. */
      yychar = YYUNDEF;
      yytoken = YYSYMBOL_YYerror;
      goto yyerrlab1;
    }
  else
    {
      yytoken = YYTRANSLATE (yychar);
      YY_SYMBOL_PRINT ("Next token is", yytoken, &yylval, &yylloc);
    }

  /* If the proper action on seeing token YYTOKEN is to reduce or to
     detect an error, take that action.  */
  yyn += yytoken;
  if (yyn < 0 || YYLAST < yyn || yycheck[yyn] != yytoken)
    goto yydefault;
  yyn = yytable[yyn];
  if (yyn <= 0)
    {
      if (yytable_value_is_error (yyn))
        goto yyerrlab;
      yyn = -yyn;
      goto yyreduce;
    }

  /* Count tokens shifted since error; after three, turn off error
     status.  */
  if (yyerrstatus)
    yyerrstatus--;

  /* Shift the lookahead token.  */
  YY_SYMBOL_PRINT ("Shifting", yytoken, &yylval, &yylloc);
  yystate = yyn;
  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  *++yyvsp = yylval;
  YY_IGNORE_MAYBE_UNINITIALIZED_END

  /* Discard the shifted token.  */
  yychar = YYEMPTY;
  goto yynewstate;


/*-----------------------------------------------------------.
| yydefault -- do the default action for the current state.  |
`-----------------------------------------------------------*/
yydefault:
  yyn = yydefact[yystate];
  if (yyn == 0)
    goto yyerrlab;
  goto yyreduce;


/*-----------------------------.
| yyreduce -- do a reduction.  |
`-----------------------------*/
yyreduce:
  /* yyn is the number of a rule to reduce with.  */
  yylen = yyr2[yyn];

  /* If YYLEN is nonzero, implement the default value of the action:
     '$$ = $1'.

     Otherwise, the following line sets YYVAL to garbage.
     This behavior is undocumented and Bison
     users should not rely upon it.  Assigning to YYVAL
     unconditionally makes the parser a bit smaller, and it avoids a
     GCC warning that YYVAL may be used uninitialized.  */
  yyval = yyvsp[1-yylen];


  YY_REDUCE_PRINT (yyn);
  switch (yyn)
    {
  case 2: /* programa: declaracao_lista  */
#line 341 "parser.y"
      {
          syntax_tree = ast_create("Programa", 1);
          add_node(syntax_tree, (yyvsp[0].node));
      }
#line 1459 "parser.tab.c"
    break;

  case 3: /* declaracao_lista: declaracao_lista declaracao  */
#line 350 "parser.y"
      {
          (yyval.node) = (yyvsp[-1].node);
          add_node((yyval.node), (yyvsp[0].node));
      }
#line 1468 "parser.tab.c"
    break;

  case 4: /* declaracao_lista: declaracao  */
#line 355 "parser.y"
      {
          (yyval.node) = ast_create("Declaracoes", 1);
          add_node((yyval.node), (yyvsp[0].node));
      }
#line 1477 "parser.tab.c"
    break;

  case 5: /* declaracao: var_declaracao  */
#line 364 "parser.y"
      {
          (yyval.node) = (yyvsp[0].node);
      }
#line 1485 "parser.tab.c"
    break;

  case 6: /* declaracao: fun_declaracao  */
#line 368 "parser.y"
      {
          (yyval.node) = (yyvsp[0].node);
      }
#line 1493 "parser.tab.c"
    break;

  case 7: /* var_declaracao: tipo_especificador ID EOL  */
#line 376 "parser.y"
      {
          if ((yyvsp[-2].type) == TYPE_VOID)
              semantic_error((yyvsp[-1].id).name, (yyvsp[-1].id).line);

          if (!insert_symbol(
                  (yyvsp[-1].id).name, (SymbolType)(yyvsp[-2].type), current_scope,
                  0, 0, (yyvsp[-1].id).line, 0))
              semantic_error((yyvsp[-1].id).name, (yyvsp[-1].id).line);

          (yyval.node) = create_named_node("Variavel: ", (yyvsp[-1].id).name, (yyvsp[-1].id).line);

          char type_label[40];

          snprintf(type_label, sizeof(type_label),
                   "Tipo: %s", get_type_name((SymbolType)(yyvsp[-2].type)));

          add_node((yyval.node), ast_create(type_label, (yyvsp[-1].id).line));

          free((yyvsp[-1].id).name);
      }
#line 1518 "parser.tab.c"
    break;

  case 8: /* var_declaracao: tipo_especificador ID OPENKEY NUM CLOSEKEY EOL  */
#line 397 "parser.y"
      {
          if ((yyvsp[-5].type) == TYPE_VOID)
              semantic_error((yyvsp[-4].id).name, (yyvsp[-4].id).line);

          if ((yyvsp[-2].num) <= 0)
              semantic_error((yyvsp[-4].id).name, (yyvsp[-4].id).line);

          if (!insert_symbol(
                  (yyvsp[-4].id).name, (SymbolType)(yyvsp[-5].type), current_scope,
                  1, (yyvsp[-2].num), (yyvsp[-4].id).line, 0))
              semantic_error((yyvsp[-4].id).name, (yyvsp[-4].id).line);

          (yyval.node) = create_named_node("Vetor: ", (yyvsp[-4].id).name, (yyvsp[-4].id).line);

          char type_label[40];
          char size_label[40];

          snprintf(type_label, sizeof(type_label),
                   "Tipo: %s", get_type_name((SymbolType)(yyvsp[-5].type)));

          snprintf(size_label, sizeof(size_label),
                   "Tamanho: %d", (yyvsp[-2].num));

          add_node((yyval.node), ast_create(type_label, (yyvsp[-4].id).line));
          add_node((yyval.node), ast_create(size_label, (yyvsp[-4].id).line));

          free((yyvsp[-4].id).name);
      }
#line 1551 "parser.tab.c"
    break;

  case 9: /* tipo_especificador: INT  */
#line 430 "parser.y"
      {
          (yyval.type) = TYPE_INT;
      }
#line 1559 "parser.tab.c"
    break;

  case 10: /* tipo_especificador: VOID  */
#line 434 "parser.y"
      {
          (yyval.type) = TYPE_VOID;
      }
#line 1567 "parser.tab.c"
    break;

  case 11: /* @1: %empty  */
#line 442 "parser.y"
      {
          current_function_registered =
              insert_symbol(
                  (yyvsp[0].id).name, TYPE_FUNCTION, "global",
                  0, 0, (yyvsp[0].id).line, 0
              );

          current_function_return_type = (SymbolType)(yyvsp[-1].type);

          snprintf(current_function_name,
                   sizeof(current_function_name),
                   "%s", (yyvsp[0].id).name);

          current_function_line = (yyvsp[0].id).line;

          if (!current_function_registered)
              semantic_error((yyvsp[0].id).name, (yyvsp[0].id).line);
          else
              set_function_return_type((yyvsp[0].id).name, (SymbolType)(yyvsp[-1].type));

          snprintf(current_scope, MAX_SCOPE, "%s", (yyvsp[0].id).name);

          (yyval.node) = create_named_node("Funcao: ", (yyvsp[0].id).name, (yyvsp[0].id).line);

          char return_label[40];

          snprintf(return_label, sizeof(return_label),
                   "Retorno: %s", get_type_name((SymbolType)(yyvsp[-1].type)));

          add_node((yyval.node), ast_create(return_label, (yyvsp[0].id).line));

          free((yyvsp[0].id).name);
      }
#line 1605 "parser.tab.c"
    break;

  case 12: /* fun_declaracao: tipo_especificador ID @1 OPENPAR params CLOSEPAR composto_decl  */
#line 476 "parser.y"
      {
          (yyval.node) = (yyvsp[-4].node);

          add_node((yyval.node), (yyvsp[-2].node));
          add_node((yyval.node), (yyvsp[0].stmt).node);

          /* Funcao int precisa garantir um retorno em todos
             os caminhos possiveis de execucao. */
          if (current_function_registered &&
              current_function_return_type == TYPE_INT &&
              !(yyvsp[0].stmt).guarantees_return) {

              semantic_error(
                  current_function_name,
                  current_function_line
              );
          }

          strcpy(current_scope, "global");

          current_function_registered = 0;
          current_function_return_type = TYPE_VOID;
          current_function_name[0] = '\0';
          current_function_line = 0;
      }
#line 1635 "parser.tab.c"
    break;

  case 13: /* params: param_lista  */
#line 506 "parser.y"
      {
          (yyval.node) = (yyvsp[0].node);
      }
#line 1643 "parser.tab.c"
    break;

  case 14: /* params: VOID  */
#line 510 "parser.y"
      {
          (yyval.node) = ast_create("Parametros: void", 0);
      }
#line 1651 "parser.tab.c"
    break;

  case 15: /* param_lista: param_lista COMMA param  */
#line 518 "parser.y"
      {
          (yyval.node) = (yyvsp[-2].node);
          add_node((yyval.node), (yyvsp[0].node));
      }
#line 1660 "parser.tab.c"
    break;

  case 16: /* param_lista: param  */
#line 523 "parser.y"
      {
          (yyval.node) = ast_create("Parametros", 0);
          add_node((yyval.node), (yyvsp[0].node));
      }
#line 1669 "parser.tab.c"
    break;

  case 17: /* param: tipo_especificador ID  */
#line 532 "parser.y"
      {
          if ((yyvsp[-1].type) == TYPE_VOID)
              semantic_error((yyvsp[0].id).name, (yyvsp[0].id).line);

          int inserted = insert_symbol(
              (yyvsp[0].id).name, (SymbolType)(yyvsp[-1].type), current_scope,
              0, 0, (yyvsp[0].id).line, 0
          );

          if (!inserted)
              semantic_error((yyvsp[0].id).name, (yyvsp[0].id).line);

          if (current_function_registered && inserted)
              add_function_param(current_scope, (SymbolType)(yyvsp[-1].type), 0);

          (yyval.node) = create_named_node("Parametro: ", (yyvsp[0].id).name, (yyvsp[0].id).line);

          char type_label[40];

          snprintf(type_label, sizeof(type_label),
                   "Tipo: %s", get_type_name((SymbolType)(yyvsp[-1].type)));

          add_node((yyval.node), ast_create(type_label, (yyvsp[0].id).line));

          free((yyvsp[0].id).name);
      }
#line 1700 "parser.tab.c"
    break;

  case 18: /* param: tipo_especificador ID OPENKEY CLOSEKEY  */
#line 559 "parser.y"
      {
          if ((yyvsp[-3].type) == TYPE_VOID)
              semantic_error((yyvsp[-2].id).name, (yyvsp[-2].id).line);

          int inserted = insert_symbol(
              (yyvsp[-2].id).name, (SymbolType)(yyvsp[-3].type), current_scope,
              1, -1, (yyvsp[-2].id).line, 0
          );

          if (!inserted)
              semantic_error((yyvsp[-2].id).name, (yyvsp[-2].id).line);

          if (current_function_registered && inserted)
              add_function_param(current_scope, (SymbolType)(yyvsp[-3].type), 1);

          (yyval.node) = create_named_node("Parametro vetor: ", (yyvsp[-2].id).name, (yyvsp[-2].id).line);

          char type_label[40];

          snprintf(type_label, sizeof(type_label),
                   "Tipo: %s[]", get_type_name((SymbolType)(yyvsp[-3].type)));

          add_node((yyval.node), ast_create(type_label, (yyvsp[-2].id).line));

          free((yyvsp[-2].id).name);
      }
#line 1731 "parser.tab.c"
    break;

  case 19: /* composto_decl: OPENCOL local_declaracoes statement_lista CLOSECOL  */
#line 590 "parser.y"
      {
          (yyval.stmt).node = ast_create("Bloco", 0);

          add_node((yyval.stmt).node, (yyvsp[-2].node));
          add_node((yyval.stmt).node, (yyvsp[-1].stmt).node);

          (yyval.stmt).guarantees_return = (yyvsp[-1].stmt).guarantees_return;
      }
#line 1744 "parser.tab.c"
    break;

  case 20: /* local_declaracoes: local_declaracoes var_declaracao  */
#line 603 "parser.y"
      {
          (yyval.node) = (yyvsp[-1].node);
          add_node((yyval.node), (yyvsp[0].node));
      }
#line 1753 "parser.tab.c"
    break;

  case 21: /* local_declaracoes: %empty  */
#line 608 "parser.y"
      {
          (yyval.node) = ast_create("Declaracoes locais", 0);
      }
#line 1761 "parser.tab.c"
    break;

  case 22: /* statement_lista: statement_lista statement  */
#line 616 "parser.y"
      {
          (yyval.stmt).node = (yyvsp[-1].stmt).node;
          add_node((yyval.stmt).node, (yyvsp[0].stmt).node);

          /*
             Em uma sequencia de comandos, se algum comando
             garante retorno, os caminhos que chegam ate ele
             tambem terminam com retorno.

             Exemplo:
             if (x > 0) x = 10;
             return x;
          */
          (yyval.stmt).guarantees_return =
              (yyvsp[-1].stmt).guarantees_return || (yyvsp[0].stmt).guarantees_return;
      }
#line 1782 "parser.tab.c"
    break;

  case 23: /* statement_lista: %empty  */
#line 633 "parser.y"
      {
          (yyval.stmt).node = ast_create("Comandos", 0);
          (yyval.stmt).guarantees_return = 0;
      }
#line 1791 "parser.tab.c"
    break;

  case 24: /* statement: expressao_decl  */
#line 642 "parser.y"
      {
          (yyval.stmt) = (yyvsp[0].stmt);
      }
#line 1799 "parser.tab.c"
    break;

  case 25: /* statement: composto_decl  */
#line 646 "parser.y"
      {
          (yyval.stmt) = (yyvsp[0].stmt);
      }
#line 1807 "parser.tab.c"
    break;

  case 26: /* statement: selecao_decl  */
#line 650 "parser.y"
      {
          (yyval.stmt) = (yyvsp[0].stmt);
      }
#line 1815 "parser.tab.c"
    break;

  case 27: /* statement: iteracao_decl  */
#line 654 "parser.y"
      {
          (yyval.stmt) = (yyvsp[0].stmt);
      }
#line 1823 "parser.tab.c"
    break;

  case 28: /* statement: retorno_decl  */
#line 658 "parser.y"
      {
          (yyval.stmt) = (yyvsp[0].stmt);
      }
#line 1831 "parser.tab.c"
    break;

  case 29: /* expressao_decl: expressao EOL  */
#line 666 "parser.y"
      {
          (yyval.stmt).node = ast_create("Expressao", (yyvsp[-1].expr).line);
          add_node((yyval.stmt).node, (yyvsp[-1].expr).ast);

          (yyval.stmt).guarantees_return = 0;
      }
#line 1842 "parser.tab.c"
    break;

  case 30: /* expressao_decl: EOL  */
#line 673 "parser.y"
      {
          (yyval.stmt).node = ast_create("Comando vazio", count_line);
          (yyval.stmt).guarantees_return = 0;
      }
#line 1851 "parser.tab.c"
    break;

  case 31: /* selecao_decl: IF OPENPAR expressao CLOSEPAR statement  */
#line 682 "parser.y"
      {
          check_int_scalar((yyvsp[-2].expr), "if");

          (yyval.stmt).node = ast_create("IF", (yyvsp[-2].expr).line);

          add_node((yyval.stmt).node, (yyvsp[-2].expr).ast);
          add_node((yyval.stmt).node, (yyvsp[0].stmt).node);

          /* Sem else, a condicao pode ser falsa. */
          (yyval.stmt).guarantees_return = 0;
      }
#line 1867 "parser.tab.c"
    break;

  case 32: /* selecao_decl: IF OPENPAR expressao CLOSEPAR statement ELSE statement  */
#line 694 "parser.y"
      {
          check_int_scalar((yyvsp[-4].expr), "if");

          (yyval.stmt).node = ast_create("IF-ELSE", (yyvsp[-4].expr).line);

          add_node((yyval.stmt).node, (yyvsp[-4].expr).ast);
          add_node((yyval.stmt).node, (yyvsp[-2].stmt).node);
          add_node((yyval.stmt).node, (yyvsp[0].stmt).node);

          /*
             O if-else garante retorno somente quando
             os dois caminhos possuem retorno garantido.
          */
          (yyval.stmt).guarantees_return =
              (yyvsp[-2].stmt).guarantees_return && (yyvsp[0].stmt).guarantees_return;
      }
#line 1888 "parser.tab.c"
    break;

  case 33: /* iteracao_decl: WHILE OPENPAR expressao CLOSEPAR statement  */
#line 715 "parser.y"
      {
          check_int_scalar((yyvsp[-2].expr), "while");

          (yyval.stmt).node = ast_create("WHILE", (yyvsp[-2].expr).line);

          add_node((yyval.stmt).node, (yyvsp[-2].expr).ast);
          add_node((yyval.stmt).node, (yyvsp[0].stmt).node);

          /* O while pode nao executar nenhuma vez. */
          (yyval.stmt).guarantees_return = 0;
      }
#line 1904 "parser.tab.c"
    break;

  case 34: /* retorno_decl: RET EOL  */
#line 731 "parser.y"
      {
          check_empty_return(count_line);

          (yyval.stmt).node = ast_create("RETURN", count_line);
          (yyval.stmt).guarantees_return = 1;
      }
#line 1915 "parser.tab.c"
    break;

  case 35: /* retorno_decl: RET expressao EOL  */
#line 738 "parser.y"
      {
          check_value_return((yyvsp[-1].expr));

          (yyval.stmt).node = ast_create("RETURN", (yyvsp[-1].expr).line);

          add_node((yyval.stmt).node, (yyvsp[-1].expr).ast);

          (yyval.stmt).guarantees_return = 1;
      }
#line 1929 "parser.tab.c"
    break;

  case 36: /* expressao: var ATR expressao  */
#line 752 "parser.y"
      {
          check_int_scalar((yyvsp[-2].expr), "atribuicao");
          check_int_scalar((yyvsp[0].expr), "atribuicao");

          (yyval.expr).type = TYPE_INT;
          (yyval.expr).is_array = 0;
          (yyval.expr).line = (yyvsp[-2].expr).line;

          (yyval.expr).ast = ast_create("Atribuicao", (yyvsp[-2].expr).line);

          add_node((yyval.expr).ast, (yyvsp[-2].expr).ast);
          add_node((yyval.expr).ast, (yyvsp[0].expr).ast);
      }
#line 1947 "parser.tab.c"
    break;

  case 37: /* expressao: simples_expressao  */
#line 766 "parser.y"
      {
          (yyval.expr) = (yyvsp[0].expr);
      }
#line 1955 "parser.tab.c"
    break;

  case 38: /* var: ID  */
#line 774 "parser.y"
      {
          (yyval.expr) = resolve_variable((yyvsp[0].id).name, (yyvsp[0].id).line);
          free((yyvsp[0].id).name);
      }
#line 1964 "parser.tab.c"
    break;

  case 39: /* var: ID OPENKEY expressao CLOSEKEY  */
#line 779 "parser.y"
      {
          (yyval.expr) = resolve_array_access((yyvsp[-3].id).name, (yyvsp[-3].id).line, (yyvsp[-1].expr));
          free((yyvsp[-3].id).name);
      }
#line 1973 "parser.tab.c"
    break;

  case 40: /* simples_expressao: soma_expressao relacional soma_expressao  */
#line 788 "parser.y"
      {
          check_int_scalar((yyvsp[-2].expr), "expressao");
          check_int_scalar((yyvsp[0].expr), "expressao");

          (yyval.expr) = create_binary_expression((yyvsp[-1].text), (yyvsp[-2].expr), (yyvsp[0].expr));
      }
#line 1984 "parser.tab.c"
    break;

  case 41: /* simples_expressao: soma_expressao  */
#line 795 "parser.y"
      {
          (yyval.expr) = (yyvsp[0].expr);
      }
#line 1992 "parser.tab.c"
    break;

  case 42: /* relacional: MINE  */
#line 802 "parser.y"
            { (yyval.text) = "Menor ou igual"; }
#line 1998 "parser.tab.c"
    break;

  case 43: /* relacional: MINOR  */
#line 803 "parser.y"
            { (yyval.text) = "Menor"; }
#line 2004 "parser.tab.c"
    break;

  case 44: /* relacional: MAJE  */
#line 804 "parser.y"
            { (yyval.text) = "Maior ou igual"; }
#line 2010 "parser.tab.c"
    break;

  case 45: /* relacional: MAJOR  */
#line 805 "parser.y"
            { (yyval.text) = "Maior"; }
#line 2016 "parser.tab.c"
    break;

  case 46: /* relacional: EQUAL  */
#line 806 "parser.y"
            { (yyval.text) = "Igual"; }
#line 2022 "parser.tab.c"
    break;

  case 47: /* relacional: DIFF  */
#line 807 "parser.y"
            { (yyval.text) = "Diferente"; }
#line 2028 "parser.tab.c"
    break;

  case 48: /* soma_expressao: soma_expressao soma termo  */
#line 813 "parser.y"
      {
          check_int_scalar((yyvsp[-2].expr), "operacao");
          check_int_scalar((yyvsp[0].expr), "operacao");

          (yyval.expr) = create_binary_expression((yyvsp[-1].text), (yyvsp[-2].expr), (yyvsp[0].expr));
      }
#line 2039 "parser.tab.c"
    break;

  case 49: /* soma_expressao: termo  */
#line 820 "parser.y"
      {
          (yyval.expr) = (yyvsp[0].expr);
      }
#line 2047 "parser.tab.c"
    break;

  case 50: /* soma: SUM  */
#line 827 "parser.y"
            { (yyval.text) = "Adicao"; }
#line 2053 "parser.tab.c"
    break;

  case 51: /* soma: MINUS  */
#line 828 "parser.y"
            { (yyval.text) = "Subtracao"; }
#line 2059 "parser.tab.c"
    break;

  case 52: /* termo: termo mult fator  */
#line 834 "parser.y"
      {
          check_int_scalar((yyvsp[-2].expr), "operacao");
          check_int_scalar((yyvsp[0].expr), "operacao");

          (yyval.expr) = create_binary_expression((yyvsp[-1].text), (yyvsp[-2].expr), (yyvsp[0].expr));
      }
#line 2070 "parser.tab.c"
    break;

  case 53: /* termo: fator  */
#line 841 "parser.y"
      {
          (yyval.expr) = (yyvsp[0].expr);
      }
#line 2078 "parser.tab.c"
    break;

  case 54: /* mult: MULT  */
#line 848 "parser.y"
           { (yyval.text) = "Multiplicacao"; }
#line 2084 "parser.tab.c"
    break;

  case 55: /* mult: DIV  */
#line 849 "parser.y"
           { (yyval.text) = "Divisao"; }
#line 2090 "parser.tab.c"
    break;

  case 56: /* fator: OPENPAR expressao CLOSEPAR  */
#line 855 "parser.y"
      {
          (yyval.expr) = (yyvsp[-1].expr);
      }
#line 2098 "parser.tab.c"
    break;

  case 57: /* fator: var  */
#line 859 "parser.y"
      {
          (yyval.expr) = (yyvsp[0].expr);
      }
#line 2106 "parser.tab.c"
    break;

  case 58: /* fator: ativacao  */
#line 863 "parser.y"
      {
          (yyval.expr) = (yyvsp[0].expr);
      }
#line 2114 "parser.tab.c"
    break;

  case 59: /* fator: NUM  */
#line 867 "parser.y"
      {
          (yyval.expr).type = TYPE_INT;
          (yyval.expr).is_array = 0;
          (yyval.expr).line = count_line;

          char number_label[50];

          snprintf(number_label, sizeof(number_label),
                   "Numero: %d", (yyvsp[0].num));

          (yyval.expr).ast = ast_create(number_label, count_line);
      }
#line 2131 "parser.tab.c"
    break;

  case 60: /* ativacao: ID OPENPAR args CLOSEPAR  */
#line 884 "parser.y"
      {
          (yyval.expr) = check_function_call((yyvsp[-3].id).name, (yyvsp[-3].id).line, (yyvsp[-1].args));
          free((yyvsp[-3].id).name);
      }
#line 2140 "parser.tab.c"
    break;

  case 61: /* args: arg_lista  */
#line 893 "parser.y"
      {
          (yyval.args) = (yyvsp[0].args);
      }
#line 2148 "parser.tab.c"
    break;

  case 62: /* args: %empty  */
#line 897 "parser.y"
      {
          (yyval.args).count = 0;
          (yyval.args).ast = ast_create("Argumentos", 0);
      }
#line 2157 "parser.tab.c"
    break;

  case 63: /* arg_lista: arg_lista COMMA expressao  */
#line 906 "parser.y"
      {
          (yyval.args) = (yyvsp[-2].args);

          if ((yyval.args).count < MAX_PARAMS)
              (yyval.args).items[(yyval.args).count] = (yyvsp[0].expr);

          (yyval.args).count++;

          add_node((yyval.args).ast, (yyvsp[0].expr).ast);
      }
#line 2172 "parser.tab.c"
    break;

  case 64: /* arg_lista: expressao  */
#line 917 "parser.y"
      {
          (yyval.args).count = 1;
          (yyval.args).items[0] = (yyvsp[0].expr);

          (yyval.args).ast = ast_create("Argumentos", 0);
          add_node((yyval.args).ast, (yyvsp[0].expr).ast);
      }
#line 2184 "parser.tab.c"
    break;


#line 2188 "parser.tab.c"

      default: break;
    }
  /* User semantic actions sometimes alter yychar, and that requires
     that yytoken be updated with the new translation.  We take the
     approach of translating immediately before every use of yytoken.
     One alternative is translating here after every semantic action,
     but that translation would be missed if the semantic action invokes
     YYABORT, YYACCEPT, or YYERROR immediately after altering yychar or
     if it invokes YYBACKUP.  In the case of YYABORT or YYACCEPT, an
     incorrect destructor might then be invoked immediately.  In the
     case of YYERROR or YYBACKUP, subsequent parser actions might lead
     to an incorrect destructor call or verbose syntax error message
     before the lookahead is translated.  */
  YY_SYMBOL_PRINT ("-> $$ =", YY_CAST (yysymbol_kind_t, yyr1[yyn]), &yyval, &yyloc);

  YYPOPSTACK (yylen);
  yylen = 0;

  *++yyvsp = yyval;

  /* Now 'shift' the result of the reduction.  Determine what state
     that goes to, based on the state we popped back to and the rule
     number reduced by.  */
  {
    const int yylhs = yyr1[yyn] - YYNTOKENS;
    const int yyi = yypgoto[yylhs] + *yyssp;
    yystate = (0 <= yyi && yyi <= YYLAST && yycheck[yyi] == *yyssp
               ? yytable[yyi]
               : yydefgoto[yylhs]);
  }

  goto yynewstate;


/*--------------------------------------.
| yyerrlab -- here on detecting error.  |
`--------------------------------------*/
yyerrlab:
  /* Make sure we have latest lookahead translation.  See comments at
     user semantic actions for why this is necessary.  */
  yytoken = yychar == YYEMPTY ? YYSYMBOL_YYEMPTY : YYTRANSLATE (yychar);
  /* If not already recovering from an error, report this error.  */
  if (!yyerrstatus)
    {
      ++yynerrs;
      yyerror (YY_("syntax error"));
    }

  if (yyerrstatus == 3)
    {
      /* If just tried and failed to reuse lookahead token after an
         error, discard it.  */

      if (yychar <= FIM)
        {
          /* Return failure if at end of input.  */
          if (yychar == FIM)
            YYABORT;
        }
      else
        {
          yydestruct ("Error: discarding",
                      yytoken, &yylval);
          yychar = YYEMPTY;
        }
    }

  /* Else will try to reuse lookahead token after shifting the error
     token.  */
  goto yyerrlab1;


/*---------------------------------------------------.
| yyerrorlab -- error raised explicitly by YYERROR.  |
`---------------------------------------------------*/
yyerrorlab:
  /* Pacify compilers when the user code never invokes YYERROR and the
     label yyerrorlab therefore never appears in user code.  */
  if (0)
    YYERROR;
  ++yynerrs;

  /* Do not reclaim the symbols of the rule whose action triggered
     this YYERROR.  */
  YYPOPSTACK (yylen);
  yylen = 0;
  YY_STACK_PRINT (yyss, yyssp);
  yystate = *yyssp;
  goto yyerrlab1;


/*-------------------------------------------------------------.
| yyerrlab1 -- common code for both syntax error and YYERROR.  |
`-------------------------------------------------------------*/
yyerrlab1:
  yyerrstatus = 3;      /* Each real token shifted decrements this.  */

  /* Pop stack until we find a state that shifts the error token.  */
  for (;;)
    {
      yyn = yypact[yystate];
      if (!yypact_value_is_default (yyn))
        {
          yyn += YYSYMBOL_YYerror;
          if (0 <= yyn && yyn <= YYLAST && yycheck[yyn] == YYSYMBOL_YYerror)
            {
              yyn = yytable[yyn];
              if (0 < yyn)
                break;
            }
        }

      /* Pop the current state because it cannot handle the error token.  */
      if (yyssp == yyss)
        YYABORT;


      yydestruct ("Error: popping",
                  YY_ACCESSING_SYMBOL (yystate), yyvsp);
      YYPOPSTACK (1);
      yystate = *yyssp;
      YY_STACK_PRINT (yyss, yyssp);
    }

  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  *++yyvsp = yylval;
  YY_IGNORE_MAYBE_UNINITIALIZED_END


  /* Shift the error token.  */
  YY_SYMBOL_PRINT ("Shifting", YY_ACCESSING_SYMBOL (yyn), yyvsp, yylsp);

  yystate = yyn;
  goto yynewstate;


/*-------------------------------------.
| yyacceptlab -- YYACCEPT comes here.  |
`-------------------------------------*/
yyacceptlab:
  yyresult = 0;
  goto yyreturnlab;


/*-----------------------------------.
| yyabortlab -- YYABORT comes here.  |
`-----------------------------------*/
yyabortlab:
  yyresult = 1;
  goto yyreturnlab;


/*-----------------------------------------------------------.
| yyexhaustedlab -- YYNOMEM (memory exhaustion) comes here.  |
`-----------------------------------------------------------*/
yyexhaustedlab:
  yyerror (YY_("memory exhausted"));
  yyresult = 2;
  goto yyreturnlab;


/*----------------------------------------------------------.
| yyreturnlab -- parsing is finished, clean up and return.  |
`----------------------------------------------------------*/
yyreturnlab:
  if (yychar != YYEMPTY)
    {
      /* Make sure we have latest lookahead translation.  See comments at
         user semantic actions for why this is necessary.  */
      yytoken = YYTRANSLATE (yychar);
      yydestruct ("Cleanup: discarding lookahead",
                  yytoken, &yylval);
    }
  /* Do not reclaim the symbols of the rule whose action triggered
     this YYABORT or YYACCEPT.  */
  YYPOPSTACK (yylen);
  YY_STACK_PRINT (yyss, yyssp);
  while (yyssp != yyss)
    {
      yydestruct ("Cleanup: popping",
                  YY_ACCESSING_SYMBOL (+*yyssp), yyvsp);
      YYPOPSTACK (1);
    }
#ifndef yyoverflow
  if (yyss != yyssa)
    YYSTACK_FREE (yyss);
#endif

  return yyresult;
}

#line 927 "parser.y"



void yyerror(const char *s)
{
    (void)s;

    if (yychar == ERR)
        return;

    fprintf(stderr,
            "ERRO SINTÁTICO: %s LINHA: %d\n",
            yytext,
            count_line);
}


int main(int argc, char *argv[])
{
    if (argc < 2) {
        printf("Uso: %s entrada.txt\n", argv[0]);
        return 1;
    }

    yyin = fopen(argv[1], "r");

    if (yyin == NULL) {
        perror("Erro ao abrir arquivo de entrada");
        return 1;
    }

    int resultado = yyparse();

    if (resultado == 0) {
        printf("\nPrograma sintaticamente correto!\n");

        print_symbol_table();

        ast_print(syntax_tree);

        if (semantic_errors > 0)
            printf("Programa possui erros semanticos.\n");
        else {
            printf("Nenhum erro semantico encontrado.\n");
            ir_generate(stdout, syntax_tree);
        }
    }
    else {
        printf("\nPrograma possui erros sintaticos.\n");
    }

    fclose(yyin);

    ast_free(syntax_tree);
    free_symbol_table();

    return resultado;
}
