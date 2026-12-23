#include "gex.h"

/* 0x42CBB0
   Puts objToPut in front of a node of a list */
void LST_InsertNodeBefore(NodeType *node, NodeType *objToPut)
{
    NodeType *before;

    before = node->nd_prev;
    objToPut->nd_prev = before;
    objToPut->nd_next = node;
    before->nd_next = objToPut;
    node->nd_prev = objToPut;
}

/* 0x42CBD0
   Puts nodeToInsert behind a node of a list */
void LST_InsertNodeAfter(NodeType *currentNode, NodeType *nodeToInsert)
{
    NodeType *after;

    after = currentNode->nd_next;
    nodeToInsert->nd_prev = currentNode;
    nodeToInsert->nd_next = after;
    after->nd_prev = nodeToInsert;
    currentNode->nd_next = nodeToInsert;
}

/* 0x42CBF0
   Takes a node out of its list */
void LST_DetachNode(NodeType *node)
{
    NodeType *before;
    NodeType *after;

    before = node->nd_prev;
    after = node->nd_next;
    before->nd_next = after;
    after->nd_prev = before;
}

/* 0x42CC00
   Puts a node at the end of a list */
void LST_AddNode(ListType *list, NodeType *obj)
{
    LST_InsertNodeBefore((NodeType *)&list->lst_tail,obj);
}

/* 0x42CC20
   Takes the last node out of a list, NULL = empty */
NodeType *LST_PopNode(ListType *list)
{
    NodeType *node;

    node = list->lst_tailPred;
    if (node->nd_prev == NULL) {
        return NULL;
    }
    LST_DetachNode(node);
    return node;
}

/* 0x42CC50
   Empty list: head points at lst_tail, lst_tailPred at the list (Amiga style) */
void LST_Init(ListType *list)
{
    list->lst_tailPred = (NodeType *)list;
    list->lst_head = (NodeType *)&list->lst_tail;
    list->lst_tail = NULL;
}
