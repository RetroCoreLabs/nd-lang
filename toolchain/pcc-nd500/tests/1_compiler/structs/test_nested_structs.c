/* Test: Nested Structures
 * Tests: Structures containing structures, complex member access
 * Status: Basic functionality test
 */

struct point {
    int x;
    int y;
};

struct size {
    int width;
    int height;
};

struct rectangle {
    struct point origin;
    struct size dimensions;
};

struct circle {
    struct point center;
    int radius;
};

struct shape {
    int type;  /* 1 = rectangle, 2 = circle */
    union {
        struct rectangle rect;
        struct circle circ;
    } data;
};

int nested_struct_access()
{
    struct rectangle r;
    int result;

    r.origin.x = 10;
    r.origin.y = 20;
    r.dimensions.width = 100;
    r.dimensions.height = 200;

    result = r.origin.x;           /* Should be 10 */
    result = r.origin.y;           /* Should be 20 */
    result = r.dimensions.width;   /* Should be 100 */
    result = r.dimensions.height;  /* Should be 200 */

    return result;
}

int nested_struct_pointer()
{
    struct rectangle r, *ptr;
    int result;

    r.origin.x = 42;
    r.origin.y = 84;

    ptr = &r;

    result = ptr->origin.x;  /* Should be 42 */
    result = ptr->origin.y;  /* Should be 84 */

    /* Modify via pointer */
    ptr->origin.x = 100;
    result = r.origin.x;  /* Should be 100 */

    return result;
}

int array_of_nested_structs()
{
    struct rectangle rects[3];
    int i, result;

    /* Initialize array */
    for (i = 0; i < 3; i = i + 1) {
        rects[i].origin.x = i * 10;
        rects[i].origin.y = i * 20;
        rects[i].dimensions.width = 100 + i;
        rects[i].dimensions.height = 200 + i;
    }

    result = rects[0].origin.x;          /* Should be 0 */
    result = rects[1].origin.y;          /* Should be 20 */
    result = rects[2].dimensions.width;  /* Should be 102 */

    return result;
}

int complex_nesting()
{
    struct shape s;
    int result;

    /* Rectangle */
    s.type = 1;
    s.data.rect.origin.x = 10;
    s.data.rect.origin.y = 20;
    s.data.rect.dimensions.width = 50;
    s.data.rect.dimensions.height = 60;

    result = s.data.rect.origin.x;  /* Should be 10 */

    /* Circle (reuse same union) */
    s.type = 2;
    s.data.circ.center.x = 100;
    s.data.circ.center.y = 200;
    s.data.circ.radius = 50;

    result = s.data.circ.center.x;  /* Should be 100 */
    result = s.data.circ.radius;    /* Should be 50 */

    return result;
}

int pointer_to_nested_member()
{
    struct rectangle r;
    struct point *p_ptr;
    int result;

    r.origin.x = 42;
    r.origin.y = 84;

    /* Pointer to nested struct */
    p_ptr = &r.origin;

    result = p_ptr->x;  /* Should be 42 */
    result = p_ptr->y;  /* Should be 84 */

    /* Modify via pointer */
    p_ptr->x = 100;
    result = r.origin.x;  /* Should be 100 */

    return result;
}

int main()
{
    int result;

    /* Test nested struct access */
    result = nested_struct_access();  /* Should be 200 */

    /* Test nested struct pointer */
    result = nested_struct_pointer();  /* Should be 100 */

    /* Test array of nested structs */
    result = array_of_nested_structs();  /* Should be 102 */

    /* Test complex nesting */
    result = complex_nesting();  /* Should be 50 */

    /* Test pointer to nested member */
    result = pointer_to_nested_member();  /* Should be 100 */

    return result;
}
