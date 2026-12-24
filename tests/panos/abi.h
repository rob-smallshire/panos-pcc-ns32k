/* Shared by a file compiled with PCC and one compiled with Acorn's cc: K&R C, as cc wants */
struct tiny { char c; };
struct three { char c[3]; };
struct pair { int x, y; };
struct mixed { short s; double d; char c; };
struct block { int a[12]; };
