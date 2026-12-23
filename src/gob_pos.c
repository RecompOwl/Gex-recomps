#include "gex.h"

/* 0x431730
   Child object: position from relative to the parent to the world */
void GOB_MakePosAbsolute(GXObject *obj)
{
    int x;
    int y;
    GXObject *grandParent;
    GXObject *parent;

    x = 0;
    parent = obj->gob_parent;
    if (parent != NULL) {
        y = 0;
        grandParent = parent->gob_parent;
        while (grandParent != NULL) {
            x += parent->gob_xpos;
            y += parent->gob_ypos;
            parent = parent->gob_parent;
            grandParent = parent->gob_parent;
        }
        x = parent->gob_xpos + obj->gob_xpos + x;
        obj->gob_xpos = x;
        obj->gob_last_x = x;
        y = parent->gob_ypos + obj->gob_ypos + y;
        obj->gob_ypos = y;
        obj->gob_last_y = y;
    }
}

/* 0x4317B0
   Child object: position from the world to relative to the parent */
void GOB_MakePosRelative(GXObject *obj)
{
    GXObject *parent;

    parent = obj->gob_parent;
    if (parent != NULL) {
        obj->gob_xpos -= parent->gob_xpos;
        obj->gob_ypos -= parent->gob_ypos;
    }
}

/* 0x4317E0
   GOB_MakePosRelative for the object, its children and siblings */
void GOB_MakeTreePosRelative(GXObject *obj)
{
    if (obj->gob_sibling != NULL) {
        GOB_MakeTreePosRelative(obj->gob_sibling);
    }
    if (obj->gob_child != NULL) {
        GOB_MakeTreePosRelative(obj->gob_child);
    }
    GOB_MakePosRelative(obj);
}
