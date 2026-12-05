#include "diff.h"

/*
Написать верификатор

добавить в структуре нода родителя, чтобы легче дебажить

поделить на функции упрощалку                                    ------achieved

функция skip space                                               ------achieved

побольше функций для диффиринцирования (sinx, cosx, lnx, степени) --- achieved

можно поддерживать разные переменные (x,y,z .... массив из 26 элементов, подумать)

дебажный дамп дерева , по шагам (сделать массив строк с фразами, которые будут случайно выбираться и выводиться как дополнение к шагам + такой же массив с соединительными союзами) --- achieved    
*/

int main ()
{
    struct Node* manual_formula = _DIV (_ADD (_NUM (2), _VAR ('x')), _SUB (_NUM (5), _VAR ('y')));
    char* buffer         = NULL;
    struct Node* formula = NULL;

    FILE* Dump_count = fopen ("Dump_count.txt", "w");
    srand ((unsigned int) time (NULL));

    Input (&buffer, &manual_formula, &formula);

    printf ("<%s> \n\n\n\n", buffer);
    free (buffer);

    double x = 3, y = 1;
    fprintf (Dump_count, "x = %lg; y = %lg\n\n", x, y);
    double res = Count_Tree (formula, x, y, Dump_count);
    printf ("Result (x=3, y=1): %lg\n", res);

    struct Node* d_formula = Diff (formula, 'x', Dump_count);
    d_formula = Simplify_Tree (d_formula, Dump_count, Dump_count);

    Output (formula, d_formula, res, Dump_count);

    fclose (Dump_count);
    Tree_Destroy (formula);
    Tree_Destroy (d_formula);
    Tree_Destroy (manual_formula);

    return 0;
}

struct Node*          New_Node                (int type, double val, struct Node* left, struct Node* right)
{
    struct Node* node = (struct Node*) calloc (1, sizeof (struct Node));
    assert (node != NULL);

    node->type  = type;
    node->val   = val;
    node->left  = left;
    node->right = right;

    return node;
}

struct Node*          Copy_Tree               (const struct Node* node)
{
    if (node == NULL)
        return NULL;

    return New_Node (node->type, node->val, Copy_Tree (node->left), Copy_Tree (node->right));
}

void                  Tree_Destroy            (struct Node* node)
{
    if (node == NULL)
        return;

    Tree_Destroy (node->left);
    Tree_Destroy (node->right);
    free (node);
}



void                  Input                   (char** buffer, struct Node** manual_formula, struct Node** formula)
{
    if (ReadFromFile ("formula.txt", buffer) > 0 && *buffer != NULL)
    {
        char* ptr = *buffer;
        *formula = Load_Tree_From_Buffer (&ptr);
        //free (*buffer);
        
    }
    else
    {
        *formula = *manual_formula;
        *manual_formula = NULL;
    }

}

int                   ReadFromFile            (const char* name_file, char** buffer)
{
    FILE* file = fopen (name_file, "r");
    if (file == NULL)
        return -1;

    int fd = fileno (file);
    struct stat st = { 0 };
    fstat (fd, &st);
    size_t size = st.st_size;

    *buffer = (char*) calloc (size + 1, sizeof (char));
    fread (*buffer, sizeof (char), size, file);
    fclose (file);

    return (int)size;
}

struct Node*          Parse_Elem_To_Node      (const char* elem_str)
{
    assert (elem_str != NULL);

    if (strcmp (elem_str, "+") == 0) return New_Node (OP, ADD, NULL, NULL);
    if (strcmp (elem_str, "-") == 0) return New_Node (OP, SUB, NULL, NULL);
    if (strcmp (elem_str, "*") == 0) return New_Node (OP, MUL, NULL, NULL);
    if (strcmp (elem_str, "/") == 0) return New_Node (OP, DIV, NULL, NULL);
    if (strcmp (elem_str, "^")   == 0) return New_Node (OP, POW, NULL, NULL);
    if (strcmp (elem_str, "sin") == 0) return New_Node (OP, SIN, NULL, NULL);
    if (strcmp (elem_str, "cos") == 0) return New_Node (OP, COS, NULL, NULL);
    if (strcmp (elem_str, "ln")  == 0) return New_Node (OP, LN,  NULL, NULL);


    char* endptr = NULL;
    double num = strtod (elem_str, &endptr);
    if (endptr != elem_str && *endptr == '\0')
        return New_Node (NUM, num, NULL, NULL);

    if (isalpha ((unsigned char)elem_str[0]) && elem_str[1] == '\0')
        return New_Node (VAR, (double)elem_str[0], NULL, NULL);


    printf ("Syntax error: unknown element '%s'\n", elem_str);
    return NULL;
}

struct Node*          Load_Tree_From_Buffer   (char** ptr)
{
    SkipSpace (ptr);

    if (**ptr == '\0')
        return NULL;

    if (**ptr == '(')
    {
        (*ptr)++;
        SkipSpace (ptr);

        if (strncmp (*ptr, "sin", 3) == 0 || strncmp (*ptr, "cos", 3) == 0 || strncmp (*ptr, "ln", 2) == 0)
        {
            char func_name[16]= { 0 };
            int k = 0;
            while (isalpha ((unsigned char)**ptr) && k < 15)
            {
                func_name[k++] = *(*ptr)++;
            }
            func_name[k] = '\0';

            struct Node* func_node = Parse_Elem_To_Node (func_name);
            if (func_node == NULL)
                return NULL;

            func_node->left  = NULL;
            func_node->right = Load_Tree_From_Buffer (ptr);

            SkipSpace (ptr);
            if (**ptr == ')')
                (*ptr)++;

            return func_node;
        }

        
        struct Node* left = Load_Tree_From_Buffer (ptr);

        SkipSpace (ptr);

        if (**ptr == ')')
        {
            (*ptr)++;
            return left;
        }

        char op_str[2] = { **ptr, '\0' };
        (*ptr)++;

        struct Node* op_node = Parse_Elem_To_Node (op_str);
        if (op_node == NULL)
        {
            Tree_Destroy (left);
            return NULL;
        }

        op_node->left  = left;
        op_node->right = Load_Tree_From_Buffer (ptr);

        SkipSpace (ptr);

        if (**ptr == ')')
            (*ptr)++;

        return op_node;
    }

    
    
    char elem_str[128] = { 0 };
    int i = 0;
    while (!isspace ((unsigned char)**ptr) &&
           **ptr != '(' && **ptr != ')' &&
           **ptr != '\0' && i < 127)
    {
        elem_str[i++] = **ptr;
        (*ptr)++;
    }
    elem_str[i] = '\0';

    struct Node* atom = Parse_Elem_To_Node (elem_str);
    if (atom == NULL)
        return NULL;

    SkipSpace (ptr);


    if (atom->type == OP && (atom->val == SIN || atom->val == COS || atom->val == LN))
    {
        atom->left  = NULL;
        atom->right = Load_Tree_From_Buffer (ptr);
    }

    return atom;


    return Parse_Elem_To_Node (elem_str);
}




void                  SkipSpace               (char **ptr)
{
    while (isspace((unsigned char)**ptr))
        (*ptr)++;
}

int                   Is_Zero                 (const struct Node* node)
{
    return (node != NULL && node->type == NUM && fabs (node->val) < 1e-9);
}

int                   Is_One                  (const struct Node* node)
{
    return (node != NULL && node->type == NUM && fabs (node->val - 1) < 1e-9);
}



struct Node*          Simplify_Tree           (struct Node* node, FILE* Dump_count, FILE* tex_file) 
{
    if (node == NULL)
        return NULL;

    if (node->type != OP)
        return node;

    node->left  = Simplify_Tree (node->left, Dump_count, tex_file);
    node->right = Simplify_Tree (node->right, Dump_count, tex_file);

    int op = (int)node->val;

    struct Node* res_return = Simplify_Num (node, op, Dump_count);
    if (res_return == NULL)
    {
        res_return = Simplify_Op (node, op);
    }

    if (res_return != NULL)
    {
        if (tex_file != NULL)
        {
            Print_Random_Phrase (tex_file);
            fprintf (tex_file, "упрощаем до: ");
            Print_Text (res_return, tex_file);
            fprintf (tex_file, "\n");
        }
        return res_return;
    }
    return node;
}

struct Node*          Simplify_Num            (struct Node* node, int op, FILE* Dump_count)
{
    if (node->left == NULL || node->right == NULL)
        return NULL;

    if (node->left->type == NUM && node->right->type == NUM)
    {
        double l   = node->left->val;
        double r   = node->right->val;
        double res = 0;

        switch (op)
        {
            case ADD: 
            {
                Dump_Count_Tree (Dump_count, l, r, "+", l+r);
                res = l + r; 
                break;
            }

            case SUB:
            { 
                Dump_Count_Tree (Dump_count, l, r, "-", l-r);
                res = l - r; 
                break;
            }

            case MUL:
            {
                Dump_Count_Tree (Dump_count, l, r, "*", l*r);
                res = l * r; 
                break;
            }

            case DIV:
            {
                if (fabs (r) < 1e-9) 
                    return NULL;

                Dump_Count_Tree (Dump_count, l, r, "/", l/r);
                res = l / r;
                break;
            }

            default:
                return NULL;
        }

        Tree_Destroy (node);
        return _NUM (res);
    }

    return NULL;
}

struct Node*          Simplify_Op             (struct Node* node, int op)
{
    struct Node* res_return = NULL;
    
    switch (op)
    {
        case ADD:
        {
            res_return = Simplify_Add (node);
            if (res_return != NULL)
            {
                return res_return;
            }

            break;
        }

        case SUB:
        {
            res_return = Simplify_Sub (node);
            if (res_return != NULL)
            {
                return res_return;
            }
            
            break;
        }

        case MUL:
        {
            res_return = Simplify_Mul (node);
            if (res_return != NULL)
            {
                return res_return;
            }
            
            break;
        }

        case DIV:
        {
            res_return = Simplify_Div (node);
            if (res_return != NULL)
            {
                return res_return;
            }
            
            break;
        }
    }

    return NULL;
}

struct Node*          Simplify_Add             (struct Node* node)
{
    if (Is_Zero (node->left))  
    {
        struct Node* keep = node->right;
        free (node->left);
        free (node);
        return keep;
    }

    if (Is_Zero (node->right)) 
    {
        struct Node* keep = node->left;
        free (node->right);
        free (node);
        return keep;
    }

    return NULL;
}

struct Node*          Simplify_Sub             (struct Node* node)
{
    if (Is_Zero (node->right)) 
    {
        struct Node* keep = node->left;
        free (node->right);
        free (node);
        return keep;
    }

    return NULL;
}

struct Node*          Simplify_Mul             (struct Node* node)
{
    if (Is_Zero (node->left) || Is_Zero (node->right)) 
    {
        Tree_Destroy (node);
        return _NUM (0);
    }
    if (Is_One (node->left))  
    {
        struct Node* keep = node->right;
        free (node->left);
        free (node);
        return keep;
    }
    if (Is_One (node->right))  
    {
        struct Node* keep = node->left;
        free (node->right);
        free (node);
        return keep;
    }

    return NULL;
}

struct Node*          Simplify_Div             (struct Node* node)
{
    if (Is_Zero (node->left))  
    {
        Tree_Destroy (node);
        return _NUM (0);
    }
    if (Is_One (node->right))  
    {
        struct Node* keep = node->left;
        free (node->right);
        free (node);
        return keep;
    }

    return NULL;
}





double                Count_Tree              (const struct Node* node, double x_val, double y_val, FILE* Dump_count)
{
    assert (node != NULL);

    if (node->type == NUM)
        return node->val;

    if (node->type == VAR)
    {
        if ((char)node->val == 'x') return x_val;
        if ((char)node->val == 'y') return y_val;
        return 0;
    }

    double l = 0;
    double r = 0;

    if ( node->left != NULL)
    {
        l = Count_Tree (node->left, x_val, y_val,  Dump_count);
    }


    if ( node->right != NULL)
    {
        r = Count_Tree (node->right, x_val, y_val, Dump_count);
    }


    switch ((int)node->val)
    {
        case ADD: 
        {
            Dump_Count_Tree (Dump_count, l, r, "+", l+r);
            return l + r;
        }
        case SUB: 
        {
            Dump_Count_Tree (Dump_count, l, r, "-", l-r);
            return l - r;
        }
        case MUL:
        {
            Dump_Count_Tree (Dump_count, l, r, "*", l*r);
            return l * r;
        }
        case DIV:
        {
            if (r != 0)
            {
                Dump_Count_Tree (Dump_count, l, r, "/", l/r);
                return (l / r);
            }
            else
            {
                fprintf (Dump_count, " Очевидно, собрались делить на ноль\n");
                return 0;
            }
        }

        case POW: 
        {
            return pow (l, r);
        }

        case SIN: 
        {
            return sin (r);
        }

        case COS: 
        {
            return cos (r);
        }

        case LN:  
        {   
            if ( r > 0)
                return log(r);
            
            else // что делать с этой ошибкой 
            {
                return 0;
            }
        }
        default:  return 0;
    }
}

struct Node*          Diff                    (const struct Node* node, char var_name, FILE* tex_file)
{
    assert (node != NULL);

    if (node->type == NUM)
        return _NUM (0);

    if (node->type == VAR)
        return ((char)node->val == var_name) ? _NUM (1) : _NUM (0);

    struct Node* res = NULL;

    if (node->type == OP)
    {
        switch ((int)node->val)
        {
            case ADD: 
            {
                res = _ADD (_DL, _DR); 
                break;
            }

            case SUB:
            { 
                res = _SUB (_DL, _DR); 
                break;
            }

            case MUL:
            { 
                res = _ADD (_MUL (_DL, _CR), _MUL (_CL, _DR)); 
                break;
            }
            case DIV: 
            {    
                res = _DIV (_SUB (_MUL (_DL, _CR), _MUL (_CL, _DR)), _MUL (_CR, _CR)); 
                break;
            }
            case SIN:
            {
                res = _MUL (_COS (_CR), _DR); 
                break;
            }
            case COS: 
            {
                res = _MUL (_SUB (_NUM (0), _SIN (_CR)), _DR); 
                break;
            }
            case LN:
            {
                res = _DIV (_DR, _CR); 
                break;
            }
            case POW:
            {
                if (node->right->type == NUM)
                {
                    double n = node->right->val;
                    res = _MUL (_MUL (_NUM (n), _POW (_CL, _NUM (n - 1))), _DL);
                }
                else
                {
                    res = _MUL (_POW (_CL, _CR),
                                _ADD (_MUL (_DR, _LN (_CL)),
                                      _DIV (_MUL (_CR, _DL), _CL)));
                }
                break;
            }
            default:
                return NULL;
        }
    }

    if (tex_file != NULL && res != NULL)
    {
        Print_Random_Phrase (tex_file);
        fprintf (tex_file, "производная (");
        Print_Text (node, tex_file);
        fprintf (tex_file, ")' = ");
        Print_Text (res, tex_file);
        fprintf (tex_file, "\n");
    }

    return res;
    return res;
}



void                  Output                  (struct Node* formula, struct Node* d_formula, double res, FILE* Dump_count)
{
    FILE* tex = fopen ("dump.tex", "w");
    if (tex != NULL)
    {
        fprintf (tex, "\\documentclass{article}\n"
                      "\\usepackage{fontspec}\n"
                      "\\setmainfont{Times New Roman}\n"
                      "\\begin{document}\n");

        Tex_Dump (formula, tex, "Исходное выражение:");
        Tex_Dump (d_formula, tex, "Производная по х:");
        fprintf  (tex, "\\end{document}\n");
        fclose   (tex);

        system ("xelatex -interaction=nonstopmode dump.tex > nul");
    }

    Save_Plot_Data (formula, Dump_count);

    FILE* gp = fopen ("plot_script.gp", "w");
    if (gp != NULL)
    {
        fprintf (gp, "set terminal pngcairo size 800,600 enhanced font 'Arial,12'\n");
        fprintf (gp, "set output 'plot.png'\n");
        fprintf (gp, "set grid\n");
        fprintf (gp, "set xlabel 'x'\n");
        fprintf (gp, "set ylabel 'y'\n");
        fprintf (gp, "set title 'Function Graph'\n");
        fprintf (gp, "plot 'plot_data.txt' using 1:2 with lines lw 2 lc rgb 'blue' title 'f(x)'\n");
        fclose (gp);

        system ("\"C:\\Program Files\\gnuplot\\bin\\gnuplot.exe\" plot_script.gp");
    }

    Graph_Dump (formula,   "formula.dot", "formula.png");
    Graph_Dump (d_formula, "diff.dot",    "diff.png");

    Html_Dump ("dump.html", res, "formula.png", "diff.png", "dump.pdf", "plot.png");
}

void                  Graph_Dump              (const struct Node* root, const char* dot_file, const char* png_file)
{
    if (root == NULL)
        return;

    FILE* out = fopen (dot_file, "w");
    if (out == NULL)
        return;

    fprintf (out, "digraph G {\n");
    fprintf (out, "  rankdir = TB;\n");
    fprintf (out, "  node [shape = Mrecord, style = filled, fontname = \"Arial\"];\n\n");

    Run_Draw (root, out);

    fprintf (out, "}\n");
    fclose (out);

    char cmd[256] = { 0 };
    snprintf (cmd, sizeof (cmd), "dot -Tpng %s -o %s", dot_file, png_file);
    system   (cmd);

}

void                  Run_Draw                (const struct Node* node, FILE* out)
{
    if (node == NULL)
        return;

    if (node->type == NUM)
    {
        fprintf (out, "  N%p [label = \"{ NUM | %lg }\", fillcolor = \"#C0E0FF\"];\n",
                (void*)node, node->val);
    }
    else if (node->type == VAR)
    {
        const char* color = "#FFE4B5";

        if ((char)node->val == 'x')
        {
            color = "#98FB98";
        }

        fprintf (out, "  N%p [label = \"{ VAR | %c }\", fillcolor = \"%s\"];\n",
                (void*)node, (char)node->val, color);
    }
    else if (node->type == OP)
    {
        const char* op_name = " ";
        const char* color   = "#FFB6C1";
        switch ((int)node->val)
        {
            case ADD: op_name = "ADD (+)"; color = "#FFD700"; break;
            case SUB: op_name = "SUB (-)"; color = "#FFA07A"; break;
            case MUL: op_name = "MUL (*)"; color = "#DDA0DD"; break;
            case DIV: op_name = "DIV (/)"; color = "#87CEFA"; break;
            case POW: op_name = "POW (^)"; color = "#F0E68C"; break;
            case SIN: op_name = "SIN";     color = "#90EE90"; break;
            case COS: op_name = "COS";     color = "#AFEEEE"; break;
            case LN:  op_name = "LN";      color = "#D8BFD8"; break;
        }
        fprintf (out, "  N%p [label = \"{ OP | %s }\", fillcolor = \"%s\"];\n",
                (void*)node, op_name, color);
    }

    if (node->left != NULL)
    {
        fprintf (out, "  N%p -> N%p [dir=both; color = \"#00bc7e\"; arrowsize = 0.7];\n", (void*)node, (void*)node->left);
        Run_Draw (node->left, out);
    }

    if (node->right != NULL)
    {
        fprintf (out, "  N%p -> N%p [dir=both; color = \"#05875c\"; arrowsize = 0.7];\n", (void*)node, (void*)node->right);
        Run_Draw (node->right, out);
    }
}

void                  Html_Dump               (const char* html_file, double eval_res,
                                               const char* img1, const char* img2, const char* pdf_file, const char* plot)
{
    assert (html_file != NULL);

    FILE* html = fopen (html_file, "w");
    if (html == NULL)
        return;

    fprintf (html, "<body style=\"background-color: #222; color: #ff0000;\">\n");

    fprintf (html, "<p style=\"text-align: center; color: red; font-size: 30px;\">DIFFERENTIATOR DUMP</p>\n");
    fprintf (html, " <p style=\"text-align: center; color: red; font-size: 30px;\"> Result: %lg </p>\n\n", eval_res);

    if (pdf_file != NULL && img2 != NULL)
    {
        fprintf (html, " <div align=\"center\" style=\"margin-bottom: 20px;\"><img src=\"FRKT_logo.png\" width=\"400\" height=\"200\"> </div>");
        
        fprintf (html, "<div style=\"display: flex; justify-content: center; align-items: flex-start; gap: 20px;\">\n");
        
        fprintf (html, "  <div style=\"display: flex; flex-direction: column; gap: 20px;\">\n");
        fprintf (html, "    <img src=\"%s\" width=\"600\" height=\"400\" style=\"border: 1px solid #555;\">\n", img2);
        fprintf (html, "    <img src=\"%s\" width=\"600\" height=\"400\" style=\"border: 1px solid #555;\">\n", plot);
        fprintf (html, "  </div>\n");
        
        fprintf (html, "  <div>\n");
        fprintf (html, "    <iframe src=\"%s#toolbar=0\" width=\"600\" height=\"820\" style=\"border: 1px solid #555;\"></iframe>\n", pdf_file);
        fprintf (html, "  </div>\n");

        fprintf (html, "</div>\n");
    }

    fprintf (html, "</body>\n");
    fclose (html);

    char cmd[256] = { 0 };
    snprintf (cmd, sizeof (cmd), "start %s", html_file);
    system   (cmd);
}

void                  Tex_Dump                (const struct Node* root, FILE* tex_file, const char* title)
{
    if (root == NULL || tex_file == NULL)
        return;

    fprintf (tex_file, "\\section*{%s}\n$$\n", title);
    Print_Tex (root, tex_file);
    fprintf (tex_file, "\n$$\n\n");
}

void                  Print_Tex               (const struct Node* node, FILE* out)
{
    if (node == NULL)
        return;

    if (node->type == NUM)
    {
        if (node->val < 0)
            fprintf (out, "(%lg)", node->val);
        else
            fprintf (out, "%lg", node->val);
        return;
    }

    if (node->type == VAR)
    {
        fprintf (out, "%c", (char)node->val);
        return;
    }

    

    if (node->type == OP)
    {
        int op = (int)node->val;

        if (op == DIV)
        {
            fprintf (out, "\\frac{");
            Print_Tex (node->left, out);
            fprintf (out, "}{");
            Print_Tex (node->right, out);
            fprintf (out, "}");
            return;
        }

        if (op == POW)
        {
            fprintf (out, "{");
            Print_Tex (node->left, out);
            fprintf (out, "}^{");
            Print_Tex (node->right, out);
            fprintf (out, "}");
            return;
        }
        
        if (op == SIN || op == COS || op == LN)
        {
            const char* name = NULL;
            if (op == SIN) 
                name = "\\sin"; 
            if (op == COS)
                name = "\\cos";
            if (op != COS && op != SIN)
                name = "\\ln";
                
            fprintf (out, "%s(", name);
            Print_Tex (node->right, out);
            fprintf (out, ")");
            return;
        }

        int need_left_brackets  = (op == MUL && node->left->type == OP && ((int)node->left->val == ADD || (int)node->left->val == SUB));
        int need_right_brackets = (op == MUL && node->right->type == OP && ((int)node->right->val == ADD || (int)node->right->val == SUB)) ||
                                  (op == SUB && node->right->type == OP && ((int)node->right->val == ADD || (int)node->right->val == SUB));

        if (need_left_brackets)
        {
            fprintf (out, "(");
        }

        Print_Tex (node->left, out);

        if (need_left_brackets)
        {
            fprintf (out, ")");
        }

        switch (op)
        {
            case ADD:
            {
                fprintf (out, " + "); 
                break;
            }

            case SUB: 
            {
                fprintf (out, " - "); 
                break;
            }

            case MUL: 
            {
                fprintf (out, " \\cdot "); 
                break;
            }

        }

        if (need_right_brackets)
        {
            fprintf (out, "(");
        }
    
        Print_Tex (node->right, out);
    
        if (need_right_brackets)
        {
            fprintf (out, ")");
        }

        
    }

    
}

void                  Print_Random_Phrase     (FILE* out)
{
    if (out == NULL)
        return;

    static const char* imbulki[] = {
        "очевидно, что…",
        "легко заметить, что…",
        "методом пристального взгляда нетрудно понять, что…",
        "не нужно быть семи пядей во лбу, чтобы увидеть, что…",
        "любому внимательному читателю сразу ясно, что…",
        "из соображений здравого смысла очевидно, что…",
        "достаточно взглянуть на это одним глазом, чтобы убедиться, что…",
        "невооружённым глазом видно, что…",
        "как показывает простейший мысленный эксперимент…",
        "интуитивно совершенно прозрачно, что…",
        "нетрудно догадаться, что…",
        "всякий, кто хоть немного знаком с предметом, скажет, что…",
        "само собой разумеется, что…",
        "тривиальным образом получаем, что…",
        "не составляет большого труда убедиться, что…",
        "из общих соображений немедленно следует, что…",
        "уже ребёнку понятно, что…",
        "остаётся лишь кивнуть в сторону очевидного факта, что…",
        "при некоторой доле внимательности становится ясно, что…",
        "читатель без труда проверит, что…",
        "не прибегая к сложным выкладкам, заключаем, что…",
        "в порядке самоочевидности отметим, что…",
        "всё это настолько прозрачно, что и доказывать нечего:…",
        "достаточно перечитать предыдущий абзац, чтобы согласиться, что…",
        "как и следовало ожидать, элементарная проверка показывает, что…"
    };

    static const char* link[] = {
        "Поскольку",
        "Так как",
        "Потому что",
        "Ибо",
        "В силу того что",
        "Ввиду того что",
        "Вследствие чего",
        "Откуда следует, что",
        "А значит,",
        "Следовательно,",
        "Стало быть,",
        "Таким образом,",
        "В связи с чем",
        "При условии что",
        "Если учесть, что",
        "Учитывая, что",
        "Несмотря на то что",
        "Хотя",
        "Тогда как",
        "Между тем как",
        "В то время как",
        "Наряду с тем что",
        "К тому же",
        "Более того,",
        "Сверх того,"
    };

    size_t n_imb  = sizeof (imbulki) / sizeof (imbulki[0]);
    size_t n_link = sizeof (link)    / sizeof (link[0]);

    size_t n_min = 0;
    if (n_link < n_imb)
    {
        n_min = n_link;
    }

    else 
    {
        n_min = n_imb;
    }

    size_t r = (size_t) rand () % n_min;
    fprintf (out, "%s %s ", link[r], imbulki[r]);
}



void                  Dump_Count_Tree         (FILE* Dump_count, double value_l, double value_r, const char* op, double result)
{
    if (Dump_count == NULL)
        return;

    Print_Random_Phrase (Dump_count);
    fprintf (Dump_count, ": %lg %s %lg = %lg\n", value_l, op, value_r, result);
}

void                  Print_Text              (const struct Node* node, FILE* out) 
{
    if (node == NULL || out == NULL)
        return;

    if (node->type == NUM)
    {
        fprintf (out, "%lg", node->val);
        return;
    }

    if (node->type == VAR)
    {
        fprintf (out, "%c", (char)node->val);
        return;
    }

    if (node->type == OP)
    {
        int op = (int)node->val;

        if (op == SIN || op == COS || op == LN)
        {
            const char* name = NULL;
            if (op == SIN )
                name =  "sin";
              
            else if (op == COS) 
                name =  "cos";
            else 
                name = "ln";
                
            fprintf (out, "%s(", name);
            Print_Text (node->right, out);
            fprintf (out, ")");
            return;
        }

        int need_l = (op == MUL && node->left->type == OP &&
                      ((int)node->left->val == ADD || (int)node->left->val == SUB));
        int need_r = (op == MUL && node->right->type == OP &&
                      ((int)node->right->val == ADD || (int)node->right->val == SUB)) ||
                     (op == SUB && node->right->type == OP &&
                      ((int)node->right->val == ADD || (int)node->right->val == SUB));

        if (need_l) fprintf (out, "(");
        Print_Text (node->left, out);
        if (need_l) fprintf (out, ")");

        switch (op)
        {
            case ADD: fprintf (out, " + "); break;
            case SUB: fprintf (out, " - "); break;
            case MUL: fprintf (out, " * "); break;
            case DIV: fprintf (out, " / "); break;
            case POW: fprintf (out, " ^ "); break;
        }

        if (need_r) fprintf (out, "(");
        Print_Text (node->right, out);
        if (need_r) fprintf (out, ")");
    }
}

void                  Save_Plot_Data         (const struct Node* formula, FILE* Dump_count)
{
    FILE* data = fopen ("plot_data.txt", "w");
    if (data == NULL) 
        return;

    for (double x = -5.0; x <= 5.0; x += 0.1)
    {
        double y = Count_Tree (formula, x, 0.0, Dump_count);
        fprintf (data, "%lg %lg\n", x, y);
    }
    
    fclose (data);
}
