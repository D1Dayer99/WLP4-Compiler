#include <bits/stdc++.h>
using namespace std;

vector<string> lines;
map<string, vector<string>> proc_signatures;
vector<string> proc_order;
map<string, map<string, string>> var_sym;
bool error = false;
map<string,int> proc_index;

int check_lvalue(int i, const string &proc, string &out_type);
int check_factor(int i, const string &proc, string &out_type);
int check_term(int i, const string &proc, string &out_type);
int check_expr(int i, const string &proc, string &out_type);
int check_statement(int i, const string &proc, int &out_next);
int check_statements(int i, const string &proc, int &out_next);
int check_test(int i, const string &proc, int &out_next);

// split line into tokens
vector<string> split_tok(const string &s) {
    vector<string> tokens;
    istringstream iss(s);
    string token;
    while (iss >> token) {
        tokens.push_back(token);
    }
    return tokens;
}

// lvalue -> ID | STAR factor | LPAREN lvalue RPAREN
int check_lvalue(int i, const string &proc, string &out_type) {
    vector<string> tokens = split_tok(lines[i]);
    // int cur = i;
    if (tokens[1] == "ID") {
        // child at i+1 is "ID name"
        string name = lines[i + 1].substr(3);
        map<string, string> &table = var_sym[proc];
        if (!table.count(name)) {
            error = true;
            return i + 1;
        }
        out_type = table[name];
        lines[i] += " : " + out_type;
        lines[i + 1] += " : " + out_type;
        return i + 1;
    } else if (tokens[1] == "STAR") {
        // child1: lines[i+1] == "STAR *"
        // child2: subtree factor at i+2
        string type = "";
        int j = check_factor(i + 2, proc, type);
        if (error) return j;
        if (type != "int*") {
            error = true;
            return j;
        }
        out_type = "int";
        lines[i] += " : " + out_type;
        return j;
    } else if (tokens[1] == "LPAREN") {
        // child1: LPAREN
        // child2: lvalue at i+2
        string type = "";
        int j = check_lvalue(i + 2, proc, type);
        if (error) return j;
        if (j + 1 >= static_cast<int>(lines.size()) || lines[j + 1].rfind("RPAREN ", 0) != 0) {
            error = true;
            return j;
        }
        out_type = type;
        lines[i] += " : " + out_type;
        return j + 1;
    } else {
        error = true;
        return i;
    }
}

// factor -> NUM | NULL | LPAREN expr RPAREN | ID | AMP lvalue | STAR factor | NEW INT LBRACK expr RBRACK
int check_factor(int i, const string &proc, string &out_type) {
    vector<string> tokens = split_tok(lines[i]);
    // int cur = i;
    if (tokens[1] == "NUM") {
        out_type = "int";
        lines[i] += " : int";
        lines[i + 1] += " : int"; // num leaf
        return i + 1;
    } else if (tokens[1] == "NULL") {
        out_type = "int*";
        lines[i] += " : int*";
        lines[i + 1] += " : int*"; // null leaf
        return i + 1;
    } else if (tokens[1] == "LPAREN") {
        // i+1 is "LPAREN ("
        string type = "";
        int j = check_expr(i + 2, proc, type);
        if (error) return j;
        if (j + 1 >= static_cast<int>(lines.size()) || lines[j + 1].rfind("RPAREN ", 0) != 0) {
            error = true;
            return j;
        }
        out_type = type;
        lines[i] += " : " + out_type;
        return j + 1;
    } else if (tokens[1] == "ID") {
        // child at i+1 is "ID name"
        string name = lines[i + 1].substr(3);
        map<string, string> &table = var_sym[proc];
        if (i + 2 < (int)lines.size()
            && lines[i + 2].rfind("LPAREN ", 0) == 0
            && table.count(name)) {
            error = true;
            return i + 2;    // point at the LPAREN
        }
        if (table.count(name)) {
            out_type = table[name];
            lines[i] += " : " + out_type;
            lines[i + 1] += " : " + out_type;
            return i + 1;
        }
        if (i + 2 < (int)lines.size() && lines[i + 2].rfind("LPAREN ", 0) == 0) { // procedure call
            vector<string> args;
            int pos = i + 3; // start after LPAREN
            int caller_pos = proc_index[proc];
            int callee_pos = proc_index[name];
            if (callee_pos > caller_pos) {
                error = true;
                return i + 2;
            }

            if (pos < (int)lines.size() && lines[pos].rfind("RPAREN ", 0) == 0) { // no arguments
                if (!proc_signatures.count(name) || !proc_signatures[name].empty()) {
                    error = true;
                    return pos;
                }
                out_type = "int";
                lines[i] += " : int";
                return pos;
            }
            if (pos >= (int)lines.size() || lines[pos].rfind("arglist ", 0) != 0) {
                error = true;
                return pos;
            }

            int last_expr_end = -1;
            while (true) {
                string type;
                int j = check_expr(pos + 1, proc, type);
                if (error) return j;
                args.push_back(type);
                if (j + 1 < (int)lines.size() && lines[j + 1].rfind("COMMA ", 0) == 0) {
                    if (j + 2 < (int)lines.size() && lines[j + 2].rfind("arglist ", 0) == 0) {
                        pos = j + 2;
                        continue;
                    } else {
                        error = true;
                        return j + 2;
                    }
                }
                last_expr_end = j;
                break;
            }

            if (last_expr_end + 1 >= (int)lines.size() || lines[last_expr_end + 1].rfind("RPAREN ", 0) != 0) {
                error = true;
                return last_expr_end + 1;
            }
            last_expr_end += 1;
            vector<string> &signature = proc_signatures[name];
            if (!proc_signatures.count(name) || signature.size() != args.size()) {
                error = true;
                return last_expr_end;
            }
            for (int k = 0; k < (int)signature.size(); ++k) {
                if (signature[k] != args[k]) {
                    error = true;
                    return last_expr_end;
                }
            }
            out_type = "int";
            lines[i] += " : " + out_type;
            return last_expr_end;
        }
        error = true; // undeclared variable
        return i + 1;
    } else if (tokens[1] == "AMP") {
        // child at i+1 is "AMP &"
        string type = "";
        int j = check_lvalue(i + 2, proc, type);
        if (error) return j;
        if (type != "int") {
            error = true;
            return j;
        }
        out_type = "int*";
        lines[i] += " : int*";
        return j;
    } else if (tokens[1] == "STAR") {
        // child at i+1 is "STAR *"
        string type = "";
        int j = check_factor(i + 2, proc, type);
        if (error) return j;
        if (type != "int*") {
            error = true;
            return j;
        }
        out_type = "int";
        lines[i] += " : int";
        return j;
    } else if (tokens[1] == "NEW") {
        // children: NEW new, INT int, LBRACK [, subtree expr, RBRACK ]
        string type = "";
        int j = check_expr(i + 4, proc, type);
        if (error) return j;
        if (type != "int") {
            error = true;
            return j;
        }
        if (j + 1 >= static_cast<int>(lines.size()) || lines[j + 1].rfind("RBRACK ", 0) != 0) {
            error = true;
            return j;
        }
        out_type = "int*";
        lines[i] += " : int*";
        return j + 1;
    } else if (tokens[1] == "GETCHAR") {
        if (i + 3 < (int)lines.size() && lines[i + 1].rfind("GETCHAR ", 0) == 0 && lines[i + 2].rfind("LPAREN ", 0) == 0 && lines[i + 3].rfind("RPAREN ", 0) == 0) {
            out_type = "int";
            lines[i] += " : int";
            return i + 3;
        } else {
            error = true;
            return i;
        }
    } else {
        error = true;
        return i;
    }
}

// term -> factor | term STAR factor | term SLASH factor | term PCT factor
int check_term(int i, const string &proc, string &out_type) {
    vector<string> tokens = split_tok(lines[i]);
    if (tokens[1] == "factor") {
        string type = "";
        int j = check_factor(i + 1, proc, type);
        if (error) return j;
        out_type = type;
        lines[i] += " : " + out_type;
        return j;
    } else if (tokens[1] == "term") {
        string type1 = "", type2 = "";
        int j = check_term(i + 1, proc, type1);
        if (error) return j;
        string op_tok = split_tok(lines[j + 1])[0];
        int k = check_factor(j + 2, proc, type2);
        if (error) return k;
        if (type1 != "int" || type2 != "int") {
            error = true;
            return k;
        }
        out_type = "int";
        lines[i] += " : int";
        return k;
    } else {
        error = true;
        return i;
    }
}

// expr -> term | expr PLUS term | expr MINUS term
int check_expr(int i, const string &proc, string &out_type) {
    vector<string> tokens = split_tok(lines[i]);
    if (tokens[1] == "term") {
        string type = "";
        int j = check_term(i + 1, proc, type);
        if (error) return j;
        out_type = type;
        lines[i] += " : " + out_type;
        return j;
    } else if (tokens[1] == "expr") {
        // tok[1]=="expr", tok[2] is PLUS or MINUS
        string type1 = "", type2 = "";
        int j = check_expr(i + 1, proc, type1);
        if (error) return j;
        string op_tok = split_tok(lines[j + 1])[0];
        int k = check_term(j + 2, proc, type2);
        if (error) return k;
        if (op_tok == "PLUS") {
            if (type1 == "int" && type2 == "int") {
                out_type = "int";
            } else if ((type1 == "int*" && type2 == "int*") || (type1 == "int" && type2 == "int*") || (type1 == "int*" && type2 == "int")) {
                out_type = "int*";
            } else {
                error = true;
                return k;
            }
        } else {
            if (type1 == "int" && type2 == "int") {
                out_type = "int";
            } else if (type1 == "int*" && type2 == "int*") {
                out_type = "int";
            } else if (type1 == "int*" && type2 == "int") {
                out_type = "int*";
            } else {
                error = true;
                return k;
            }
        }
        lines[i] += " : " + out_type;
        return k;
    } else {
        error = true;
        return i;
    }
}
 // test → expr EQ expr | expr NEQ expr | expr LT expr | expr LEQ expr | expr GT expr | expr GEQ expr
int check_test(int i, const string &proc, int &out_next) {
    string lhs;
    int j = check_expr(i + 1, proc, lhs);
    if (error) {
        out_next = j;
        return i;
    }
    string op_tok = split_tok(lines[j + 1])[0];
    if (op_tok != "EQ" && op_tok != "NE" && op_tok != "LT" && op_tok != "LE" && op_tok != "GT" && op_tok != "GE") {
        error = true;
        out_next = j + 1;
        return i;
    }
    string rhs;
    int k = check_expr(j + 2, proc, rhs);
    if (error) {
        out_next = k;
        return i;
    }
    if (lhs != rhs) {
        error = true;
        out_next = k;
        return i;
    }
    out_next = k;
    return i;
}

// statement → lvalue BECOMES expr SEMI | PRINTLN LPAREN expr RPAREN SEMI | PUTCHAR LPAREN expr RPAREN SEMI | DELETE LBRACK RBRACK expr SEMI
int check_statement(int i, const string &proc, int &out_next) {
    vector<string> tokens = split_tok(lines[i]);
    if (tokens[1] == "lvalue") {
        string lvalue_type = "";
        int j = check_lvalue(i + 1, proc, lvalue_type);
        if (error) {
            out_next = j;
            return i;
        }
        if (j + 1 >= (int)lines.size() || split_tok(lines[j + 1])[0] != "BECOMES") {
            error = true;
            out_next = j + 1;
            return j + 1;
        }

        string expr_type;
        int k = check_expr(j + 2, proc, expr_type);
        if (error) {
            out_next = k;
            return i;
        }
        if (lvalue_type != expr_type) {
            error = true;
            out_next = k;
            return i;
        }
        if (k + 1 >= (int)lines.size() || split_tok(lines[k + 1])[0] != "SEMI") {
            error = true;
            out_next = k + 1;
            return i;
        }
        out_next = k + 1;
        return i;
    } else if (tokens[1] == "PRINTLN") {
        // lines[i] == "statement PRINTLN LPAREN expr RPAREN SEMI"
        string type;
        int j = check_expr(i + 3, proc, type);
        if (error) {
            out_next = j;
            return i;
        }
        if (type != "int") {
            error = true;
            out_next = j;
            return i;
        }
        if (j + 1 >= (int)lines.size() || split_tok(lines[j + 1])[0] != "RPAREN" 
            || j + 2 >= (int)lines.size() || split_tok(lines[j + 2])[0] != "SEMI") {
            error = true;
            out_next = j + 1;
            return i;
        }
        out_next = j + 2;
        return i;
    } else if (tokens[1] == "PUTCHAR") {
        string type;
        int j = check_expr(i + 3, proc, type);
        if (error) {
            out_next = j;
            return i;
        }
        if (type != "int") {
            error = true;
            out_next = j;
            return i;
        }
        if (j + 1 >= (int)lines.size() || split_tok(lines[j + 1])[0] != "RPAREN" 
            || j + 2 >= (int)lines.size() || split_tok(lines[j + 2])[0] != "SEMI") {
            error = true;
            out_next = j + 1;
            return i;
        }
        out_next = j + 2;
        return i;
    } else if (tokens[1] == "DELETE") {
        // lines[i]=="statement DELETE LBRACK RBRACK expr SEMI"
        string type;
        int j = check_expr(i + 4, proc, type);
        if (error) {
            out_next = j;
            return i;
        }
        if (type != "int*") {
            error = true;
            out_next = j;
            return i;
        }
        if (j + 1 >= (int)lines.size() || split_tok(lines[j + 1])[0] != "SEMI") {
            error = true;
            out_next = j + 1;
            return i;
        }
        out_next = j + 1;
        return i;
    } else if (tokens[1] == "IF") {
        int lparen = i + 1;
        int after_test = -1;
        check_test(lparen + 2, proc, after_test);
        if (error) {
            out_next = after_test;
            return i;
        }
        if (after_test + 1 >= (int)lines.size() || split_tok(lines[after_test + 1])[0] != "RPAREN") {
            error = true;
            out_next = after_test + 1;
            return i;
        }
        if (after_test + 2 >= (int)lines.size() || lines[after_test + 2] != "LBRACE {") {
            error = true;
            out_next = after_test + 2;
            return i;
        }
        int then_i;
        check_statements(after_test + 3, proc, then_i);
        if (error) {
            out_next = then_i;
            return i;
        }
        if (then_i + 1 >= (int)lines.size() || lines[then_i + 1] != "RBRACE }") {
            error = true;
            out_next = then_i + 1;
            return i;
        }
        if (then_i + 2 >= (int)lines.size() || split_tok(lines[then_i + 2])[0] != "ELSE") {
            error = true; out_next = then_i + 2; return i;
        }
        if (then_i + 3 >= (int)lines.size() || lines[then_i + 3] != "LBRACE {") {
            error = true; out_next = then_i + 3; return i;
        }
        int else_i;
        check_statements(then_i + 4, proc, else_i);
        if (error) {
            out_next = else_i;
            return i;
        }
        if (else_i + 1 >= (int)lines.size() || lines[else_i + 1] != "RBRACE }") {
            error = true;
            out_next = else_i + 1;
            return i;
        }
        out_next = else_i + 1;
        return i;
    } else if (tokens[1] == "WHILE") {
        int after_test;
        check_test(i + 3, proc, after_test);
        if (error) { 
            out_next = after_test; 
            return i; 
        }
        if (after_test + 1 >= (int)lines.size() || split_tok(lines[after_test + 1])[0] != "RPAREN") {
            error = true; 
            out_next = after_test + 1; 
            return i;
        }
        if (after_test + 2 >= (int)lines.size() || lines[after_test + 2] != "LBRACE {") {
            error = true;
            out_next = after_test + 2;
            return i;
        }
        int body_end;
        check_statements(after_test + 3, proc, body_end);
        if (error) { 
            out_next = body_end; 
            return i; 
        }
        if (body_end + 1 >= (int)lines.size() || lines[body_end + 1] != "RBRACE }") {
            error = true; 
            out_next = body_end + 1; 
            return i;
        }
        out_next = body_end + 1;
        return i;
    } else {
        error = true;
        out_next = i + 1;
        return i;
    }
}

// statements → statements statement | .EMPTY
int check_statements(int i, const string &proc, int &out_next) {
    vector<string> tokens = split_tok(lines[i]);
    if (tokens[1] == ".EMPTY") {
        out_next = i;
        return i;
    } else if (tokens[1] == "statements") {
        int next1;
        check_statements(i + 1, proc, next1);
        if (error) {
            out_next = next1;
            return i;
        }
        int stmt_i = next1 + 1;
        int after_stmt = -1;
        check_statement(stmt_i, proc, after_stmt);
        if (error) {
            out_next = after_stmt;
            return stmt_i;
        }
        out_next = after_stmt;
        return i;
    } else {
        error = true;
        out_next = i;
        return i;
    }
}

int main() {
    string line;
    while (getline(cin, line)) {
        lines.push_back(line);
    }
    int n = lines.size();
    if (n == 0) {
        cout << endl;
        return 0;
    }

    // collect all procedure signatures
    for (int i = 0; i < n; i++) {
        vector<string> tokens = split_tok(lines[i]);
        if (tokens.empty()) continue;
        string name;
        vector<string> signatures;
        if (tokens[0] == "procedure") {
            if (i + 2 < n && lines[i+2].rfind("ID ", 0) == 0) {
                name = lines[i+2].substr(3);
            } else {
                error = true;
                continue;
            }
            int j = i + 3;
            while (j < n && lines[j] != "LPAREN (") {
                j++;
            }
            for (int k = j + 1; k < n && lines[k] != "RPAREN )"; k++) {
                if (lines[k].rfind("dcl type ID", 0) == 0) {
                    bool isPtr = false;
                    if (k + 1 < n && lines[k + 1].rfind("type INT STAR", 0) == 0)
                        isPtr = true;
                    int id_idx = isPtr ? k + 4 : k + 3;
                    string param = lines[id_idx].substr(3);
                    if (var_sym[name].count(param)) {
                        error = true; // duplicate parameter
                        continue;
                    }
                    signatures.push_back(isPtr ? "int*" : "int");
                    var_sym[name][param] = signatures.back();
                    lines[id_idx] += " : " + signatures.back();
                }
            }
            if (proc_signatures.count(name)) {
                error = true; // duplicate procedure definition
                continue;
            }
            proc_signatures[name] = signatures;
            proc_order.push_back(name);
        } else if (tokens[0] == "main") {
            int j = i + 1;
            while (j < n && lines[j].rfind("WAIN", 0) != 0) {
                j++;
            }
            if (j < n) {
                name = lines[j].substr(5); // WAIN
            } else {
                error = true;
                continue;
            }
            while (j < n && lines[j] != "LPAREN (") {
                j++;
            }
            if (j >= n) {
                error = true;
                continue;
            }
            int k = j + 1;
            if (k < n && lines[k].rfind("dcl type ID", 0) == 0) {
                bool isPtr1 = (k + 1 < n && lines[k + 1].rfind("type INT STAR", 0) == 0);
                string type1 = isPtr1 ? "int*" : "int";
                int id1 = isPtr1 ? k + 4 : k + 3;
                string p1 = lines[id1].substr(3);
                if (var_sym[name].count(p1)) {
                    error = true;
                    continue;
                }
                var_sym[name][p1] = type1;
                lines[id1] += " : " + type1;
                signatures.push_back(type1);
                k = id1 + 1;
            } else {
                error = true;
            }
            if (!error && k < n && lines[k] == "COMMA ,") {
                ++k;
            } else {
                error = true;
            }
            if (!error && k < n && lines[k].rfind("dcl type ID", 0) == 0) {
                bool isPtr2 = (k + 1 < n && lines[k + 1].rfind("type INT STAR", 0) == 0);
                if (isPtr2) error = true; // second parameter is int*
                string type2 = "int";
                int id2 = k + 3;
                string p2 = lines[id2].substr(3);
                if (var_sym[name].count(p2)) {
                    error = true;
                    continue;
                }
                var_sym[name][p2] = type2;
                lines[id2] += " : " + type2;
                signatures.push_back(type2);
                k = id2 + 1;
            } else { 
                error = true; 
            }
            proc_signatures[name] = signatures;
            proc_order.push_back(name);
        }
    }

    for (int idx = 0; idx < (int)proc_order.size(); ++idx) {
        proc_index[proc_order[idx]] = idx;
    }

    // second pass
    for (string &p : proc_order) {
        int i = 0;
        for (; i < n; ++i) {
            vector<string> tok = split_tok(lines[i]);
            bool isProc = tok[0] == "procedure"
                        && i + 2 < n
                        && lines[i + 2].rfind("ID " + p, 0) == 0;
            bool isMain = tok[0] == "main"
                        && i + 2 < n
                        && lines[i + 2].rfind("WAIN " + p, 0) == 0;
            if (isProc || isMain) {
                break;
            }
        }
        if (i >= n) {
            error = true;
            break;
        }

        int j = i; 
        while (j < n && lines[j] != "LBRACE {") ++j;
        if (j >= n) { 
            error = true; 
            break; 
        }
        int return_i = j + 1; 
        while (return_i < n && lines[return_i] != "RETURN return") {
            ++return_i;
        }
        for (int k = j + 1; k < return_i && !error; ++k) {
            if (lines[k].rfind("dcl type ID", 0) == 0) {
                bool isPtr = false;
                if (k + 1 < n && lines[k + 1].rfind("type INT STAR", 0) == 0) isPtr = true;
                int id = isPtr ? k + 4 : k + 3;
                string name = lines[id].substr(3);
                string type = isPtr ? "int*" : "int";
                if (var_sym[p].count(name)) { 
                    error = true; 
                    break; 
                }
                var_sym[p][name] = type;
                lines[id] += " : " + type;

                int init = id + 1;
                if (init < n && lines[init] == "BECOMES =") {
                    if (init + 1 >= n) {
                        error = true;
                        break;
                    }
                    if (lines[init + 1].rfind("NULL", 0) == 0) {
                        if (type != "int*") {
                            error = true;
                            break;
                        }
                        lines[init + 1] += " : int*";
                    } else if (lines[init + 1].rfind("NUM", 0) == 0) {
                        if (type != "int") {
                            error = true;
                            break;
                        }
                        lines[init + 1] += " : int";
                    } else {
                        error = true;
                        break;
                    }
                }
                continue;
            }
        }
        if (error) break;
        int stmts_i = j + 1;
        while (stmts_i < n && split_tok(lines[stmts_i])[0] != "statements") {
            ++stmts_i;
        }
        int after_stmts = -1;
        check_statements(stmts_i, p, after_stmts);
        if (error) break;
        if (after_stmts >= n || split_tok(lines[after_stmts+1])[0] != "RETURN") {
            error = true;
            break;
        }
        return_i = after_stmts + 1;

        // return expression subtree
        int expr_i = return_i + 1;
        if (expr_i >= n || split_tok(lines[expr_i])[0] != "expr") {
            error = true;
            break;
        }

        if (!error) {
            string return_type = "";
            int last = check_expr(expr_i, p, return_type);
            if (error || return_type != "int") {
                error = true;
            }
        }
    }


    if (error) {
        cerr << "ERROR" << endl;
        return 1;
    }

    for (const auto &l : lines) {
        cout << l << endl;
    }

    return 0;
}