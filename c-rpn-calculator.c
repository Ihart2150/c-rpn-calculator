#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <errno.h>
#include <ctype.h>

#define MAX_LEVELS 5

typedef struct Level {
	int type;	// 0 long, 1 double, 2 string
	long longvalue;
	double doublevalue;
	char stringvalue[33];
	struct Level* next;
} Level;

typedef enum { T_COMMAND, T_INT, T_FLOAT, T_STRING, T_BAD } Kind;

FILE* logfile;

void out(const char* fmt, ...) {
	va_list a, b;
	va_start(a, fmt);
	va_copy(b, a);
	vprintf(fmt, a);
	vfprintf(logfile, fmt, b);
	va_end(a);
	va_end(b);
}

Level* push(Level* head, int type, long l, double d, const char* s) {
	Level* n = malloc(sizeof(Level));
	n->type = type;
	n->longvalue = l;
	n->doublevalue = d;
	strcpy(n->stringvalue, s);
	n->next = head;
	return n;
}

Level* pop(Level* head) {
	Level* rest = head->next;
	free(head);
	return rest;
}

int count(Level* head) {
	int c = 0;
	for (; head; head = head->next)
		c++;
	return c;
}

Level* push_capped(Level* head, int type, long l, double d, const char* s) {
	head = push(head, type, l, d, s);

	if (count(head) > 5) {
		Level* cur = head;
		for (int i = 1; i < 5; i++) 
			cur = cur->next;
		free(cur->next);
		cur->next = NULL;
	}
	return head;
}

void print_rec(Level* n, int level) {
	if (!n) return;
	print_rec(n->next, level + 1);
	if (n->type == 0)
		out("%d: %ld\n", level, n->longvalue);
	else if (n->type == 1)
		out("%d: %g\n", level, n->doublevalue);
	else
		out("%d: %s\n", level, n->stringvalue);
}

void print_stack(Level* head) {
	if (!head) out("Empty Stack\n");
	else print_rec(head, 1);
}

Kind classify(const char* s, long* lval, double* dval) {
	size_t len = strlen(s);

	// Commands
	if (len == 1 && strchr("d+-*/rqw", s[0]))
		return T_COMMAND;

	// Length
	if (len == 0 || len > 32)
		return T_BAD;

	// Is it a number?
	size_t i = 0;
	int digits = 0, dots = 0;
	if (s[i] == '-' || s[i] == '+') i++;
	for (; s[i]; i++) {
		if (isdigit((unsigned char)s[i])) digits++;
		else if (s[i] == '.') dots++;
		else break;
	}
	int looks_numeric = (s[i] == '\0' && digits > 0 && dots <= 1);

	if (looks_numeric) {
		errno = 0;
		char* end;
		if (dots == 0) {
			*lval = strtol(s, &end, 10);
			if (errno == ERANGE) return T_BAD;
			return T_INT;
		} else {
			*dval = strtod(s, &end);
			if (errno == ERANGE) return T_BAD;
			return T_FLOAT;
		}
	}

	// Must be valid string
	for (i = 0; s[i]; i++) {
		if (!islower((unsigned char)s[i]) && !isdigit((unsigned char)s[i]) && s[i] != ' ')
			return T_BAD;
	}
	return T_STRING;
}

double as_double(Level* n) {
        return n->type == 0 ? (double)n->longvalue : n->doublevalue;
}

void to_text(Level* n, char* buf, size_t size) {
        if (n->type == 0)
                snprintf(buf, size, "%ld", n->longvalue);
        else if (n->type == 1)
                snprintf(buf, size, "%g", n->doublevalue);
        else
		snprintf(buf, size, "%s", n->stringvalue);
}

Level* do_drop(Level* head) {
	if (!head) {
		out("Insufficient Arguments\n");
		return head;
	}
	return pop(head);
}

Level* do_roll(Level* head) {
	if (!head) {
		out("Insufficient Arguments\n");
		return head;
	}
	if (!head->next) return head;

	Level* prev = head;
	while (prev->next->next)
		prev = prev->next;

	Level* last = prev->next;
	prev->next = NULL;
	last->next = head;
	return last;
}

Level* do_add(Level* head) {
	if (count(head) < 2) {
		out("Insufficient Arguments\n");
		return head;
	}

	Level* a = head;
	Level* b = head->next;

	if (a->type == 2 || b->type == 2) {
		char left[64], right[64], result[130];
		to_text(b, left, sizeof left);
		to_text(a, right, sizeof right);
		snprintf(result, sizeof result, "%s%s", left, right);

		if (strlen(result) > 32) {
			out("Bad Arguments\n");
			return head;
		}
		head = pop(pop(head));
		return push_capped(head, 2, 0, 0, result);
	}

	if (a->type == 0 && b->type == 0) {
		long result = b->longvalue + a->longvalue;
		head = pop(pop(head));
		return push_capped(head, 0, result, 0, "");
	}

	double result = as_double(b) + as_double(a);
	head = pop(pop(head));
	return push_capped(head, 1, 0, result, "");
}

Level* do_math(Level* head, char op) {
	if (count(head) < 2) {
        	out("Insufficient Arguments\n");
        	return head;
    	}

	Level* a = head;
	Level* b = head->next;

    	if (a->type == 2 || b->type == 2) {
        	out("Bad Arguments\n");
        	return head;
    	}

    	if (op == '/' && as_double(a) == 0) {
        	out("Bad Arguments\n");
        	return head;
    	}

    	if (a->type == 0 && b->type == 0) {
        	long result;
        	if (op == '-')      result = b->longvalue - a->longvalue;
        	else if (op == '*') result = b->longvalue * a->longvalue;
        	else                result = b->longvalue / a->longvalue;
        	head = pop(pop(head));
        	return push_capped(head, 0, result, 0, "");
    	}

    	double result;
    	if (op == '-')      result = as_double(b) - as_double(a);
    	else if (op == '*') result = as_double(b) * as_double(a);
    	else                result = as_double(b) / as_double(a);
    	head = pop(pop(head));
    	return push_capped(head, 1, 0, result, "");
}

Level* do_sub(Level* head) {
	return do_math(head, '-');
}

Level* do_mul(Level* head) {
	return do_math(head, '*');
}

Level* do_div(Level* head) {
	return do_math(head, '/');
}

int main(void) {
	logfile = fopen("prog5_log.txt", "w");
	if (!logfile) {
		printf("Count not open log file\n");
		return 1;
	}

	Level* head = NULL;
	char line[256];

	while (1) {
		print_stack(head);
		out("# ");
		if (!fgets(line, sizeof line, stdin)) break;
		line[strcspn(line, "\n")] = '\0';
		fprintf(logfile, "%s\n", line);

		long lval = 0;
		double dval = 0;
		Kind k = classify(line, &lval, &dval);

		switch (k) {
			case T_BAD:
				out("Bad Input\n");
				break;
			case T_INT:
				head = push_capped(head, 0, lval, 0, "");
				break;
			case T_FLOAT:
				head = push_capped(head, 1, 0, dval, "");
				break;
			case T_STRING:
				head = push_capped(head, 2, 0, 0, line);
				break;
			case T_COMMAND:
				switch (line[0]) {
					case 'q': fclose(logfile); return 0;
                   	 		case 'd': head = do_drop(head); break;
                    			case 'r': head = do_roll(head); break;
                    			case '+': head = do_add(head);  break;
                    			case '-': head = do_sub(head);  break;
                    			case '*': head = do_mul(head);  break;
                    			case '/': head = do_div(head);  break;
                		}
				break;
			}
		}
		fclose(logfile);
		return 0;
}
