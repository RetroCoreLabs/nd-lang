/* Test: Union Operations
 * Tests: union declarations, member access, size
 * Status: Basic functionality test
 */

/* Simple union */
union data {
    int i;
    char c;
};

/* Union with multiple types */
union value {
    int int_val;
    char char_val;
    int *ptr_val;
};

int simple_union()
{
    union data d;
    int result;

    /* Set as int */
    d.i = 42;
    result = d.i;  /* Should be 42 */

    /* Set as char */
    d.c = 'A';
    result = d.c;  /* Should be 65 ('A') */

    return result;
}

int union_overlay()
{
    union data d;
    int result;

    /* Unions overlay memory */
    d.i = 0x12345678;

    /* Access low byte through char member */
    /* Note: This is endian-dependent */
    /* On big-endian (ND-100), c might be 0x12 */
    result = d.c;

    return result;
}

int union_pointer()
{
    union value v, *ptr;
    int result;

    v.int_val = 42;
    ptr = &v;

    result = ptr->int_val;  /* Should be 42 */

    ptr->char_val = 'X';
    result = ptr->char_val;  /* Should be 'X' (88) */

    return result;
}

int union_in_struct()
{
    struct tagged_value {
        int type;
        union {
            int i;
            char c;
        } data;
    };

    struct tagged_value tv;
    int result;

    /* Store int */
    tv.type = 1;
    tv.data.i = 42;
    result = tv.data.i;  /* Should be 42 */

    /* Store char */
    tv.type = 2;
    tv.data.c = 'Z';
    result = tv.data.c;  /* Should be 'Z' (90) */

    return result;
}

int main()
{
    int result;

    /* Test simple union */
    result = simple_union();  /* Should be 65 */

    /* Test union overlay */
    result = union_overlay();  /* Endian-dependent */

    /* Test union pointer */
    result = union_pointer();  /* Should be 88 */

    /* Test union in struct */
    result = union_in_struct();  /* Should be 90 */

    return result;
}
