/* Test: Structure Operations
 * Tests: struct declarations, member access, nested structs
 * Status: Basic functionality test
 */

/* Simple structure */
struct point {
    int x;
    int y;
};

/* Structure with different types */
struct person {
    int age;
    int height;
    char initial;
};

/* Nested structure */
struct rectangle {
    struct point top_left;
    struct point bottom_right;
};

int simple_struct()
{
    struct point p;
    int result;

    p.x = 10;
    p.y = 20;

    result = p.x;  /* Should be 10 */
    result = p.y;  /* Should be 20 */

    return result;
}

int struct_assignment()
{
    struct point p1, p2;
    int result;

    p1.x = 42;
    p1.y = 84;

    /* Structure assignment */
    p2 = p1;

    result = p2.x;  /* Should be 42 */
    result = p2.y;  /* Should be 84 */

    return result;
}

int struct_pointer()
{
    struct point p, *ptr;
    int result;

    p.x = 100;
    p.y = 200;

    ptr = &p;

    /* Access via pointer using -> operator */
    result = ptr->x;  /* Should be 100 */
    result = ptr->y;  /* Should be 200 */

    /* Modify via pointer */
    ptr->x = 42;
    result = p.x;  /* Should be 42 */

    return result;
}

int struct_parameter(pt)
struct point pt;
{
    return pt.x + pt.y;
}

int struct_pointer_parameter(pt)
struct point *pt;
{
    return pt->x + pt->y;
}

int nested_struct()
{
    struct rectangle rect;
    int result;

    rect.top_left.x = 10;
    rect.top_left.y = 20;
    rect.bottom_right.x = 50;
    rect.bottom_right.y = 60;

    result = rect.top_left.x;      /* Should be 10 */
    result = rect.bottom_right.y;  /* Should be 60 */

    return result;
}

int struct_array()
{
    struct point points[3];
    int i, result;

    /* Initialize array of structs */
    points[0].x = 10;
    points[0].y = 20;
    points[1].x = 30;
    points[1].y = 40;
    points[2].x = 50;
    points[2].y = 60;

    /* Access elements */
    result = points[0].x;  /* Should be 10 */
    result = points[1].y;  /* Should be 40 */
    result = points[2].x;  /* Should be 50 */

    return result;
}

int main()
{
    int result;
    struct point p;

    /* Test simple struct */
    result = simple_struct();  /* Should be 20 */

    /* Test struct assignment */
    result = struct_assignment();  /* Should be 84 */

    /* Test struct pointer */
    result = struct_pointer();  /* Should be 42 */

    /* Test struct as parameter */
    p.x = 10;
    p.y = 32;
    result = struct_parameter(p);  /* Should be 42 */

    /* Test struct pointer parameter */
    result = struct_pointer_parameter(&p);  /* Should be 42 */

    /* Test nested struct */
    result = nested_struct();  /* Should be 60 */

    /* Test struct array */
    result = struct_array();  /* Should be 50 */

    return result;
}
