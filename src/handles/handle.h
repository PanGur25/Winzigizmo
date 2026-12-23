/* Which group a handle bit belongs to. */
#ifndef WZ_HANDLE_H
#define WZ_HANDLE_H

/* Position of each group in enum winzigizmo_op */
#define TRANSLATE_SHIFT 0
#define ROTATE_SHIFT    7
#define SCALE_SHIFT     11

/* Index of the handle within its group of count handles, or -1 */
static inline int group_index(int handle, int shift, int count)
{
    int i;
    for (i = 0; i < count; ++i) if (handle == (1 << (shift + i))) return i;
    return -1;
}
static inline int translate_index(int handle) { return group_index(handle, TRANSLATE_SHIFT, 7); }
static inline int rotate_index(int handle) { return group_index(handle, ROTATE_SHIFT, 4); }
static inline int scale_index(int handle) { return group_index(handle, SCALE_SHIFT, 7); }

#endif /* WZ_HANDLE_H */
