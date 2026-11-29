/* quadtree.c -- the quadtree.
 *
 * The top half of this file is PROVIDED (helpers and printing).
 * The bottom half is YOUR WORK: Tasks 1-4.
 */
#include <stdlib.h>
#include "quadtree.h"

/* =====================================================================
 *  PROVIDED HELPERS -- read them, use them, do not change them.
 * ===================================================================== */

/* A node is a leaf exactly when it has no children. */
int isLeaf(const QuadNode *node)
{
    return node->child[0] == NULL;
}

/* Does this box OWN the point?  The left and top edges belong to the box,
 * the right and bottom edges do not. That way a point that sits exactly on
 * a line between two boxes belongs to exactly one of them. */
int boxOwnsPoint(Box box, float x, float y)
{
    return x >= box.x && x < box.x + box.w &&
           y >= box.y && y < box.y + box.h;
}

/* Is the point inside the search square?  Here all four edges count. */
int squareContainsPoint(Box square, float x, float y)
{
    return x >= square.x && x <= square.x + square.w &&
           y >= square.y && y <= square.y + square.h;
}

/* Do two boxes touch at all?  They do NOT touch only if one is completely
 * to the left of, right of, above or below the other. */
int boxesOverlap(Box a, Box b)
{
    if (b.x > a.x + a.w) return 0;   /* b is to the right of a */
    if (b.x + b.w < a.x) return 0;   /* b is to the left of a  */
    if (b.y > a.y + a.h) return 0;   /* b is below a           */
    if (b.y + b.h < a.y) return 0;   /* b is above a           */
    return 1;
}

/* Which of the node's four children owns the point (x, y)?
 * (x >= middleX) is 0 for the left half and 1 for the right half.
 * (y >= middleY) is 0 for the top half and 1 for the bottom half.
 * So the sum below is 0 = NW, 1 = NE, 2 = SW or 3 = SE. */
int childIndexFor(const QuadNode *node, float x, float y)
{
    float middleX = node->box.x + node->box.w / 2;
    float middleY = node->box.y + node->box.h / 2;
    return (x >= middleX) + 2 * (y >= middleY);
}

/* Squared distance from (x, y) to the closest point of the box: 0 when the
 * point is inside the box. No boid inside the box can be closer to (x, y)
 * than this, which is what makes skipping boxes in qtNearest safe. */
float boxDistanceSq(Box box, float x, float y)
{
    float dx = 0, dy = 0;
    if (x < box.x)              dx = box.x - x;
    else if (x > box.x + box.w) dx = x - (box.x + box.w);
    if (y < box.y)              dy = box.y - y;
    else if (y > box.y + box.h) dy = y - (box.y + box.h);
    return dx * dx + dy * dy;
}

static int compareInts(const void *a, const void *b)
{
    int x = *(const int *)a, y = *(const int *)b;
    return (x > y) - (x < y);
}

/* Prints the tree on one line. A leaf prints as L[...] with its boid indices
 * in increasing order; an internal node prints as I(...) with its children in
 * the order NW NE SW SE. Example: I(L[0 1 3] L[2] L[] L[4]) */
static void printNode(const QuadNode *node, FILE *out)
{
    if (isLeaf(node)) {
        int n = node->boids.size;
        int *sorted = malloc((n > 0 ? n : 1) * sizeof(int));
        for (int i = 0; i < n; i++) sorted[i] = node->boids.data[i];
        qsort(sorted, n, sizeof(int), compareInts);
        fputs("L[", out);
        for (int i = 0; i < n; i++) fprintf(out, i == 0 ? "%d" : " %d", sorted[i]);
        fputs("]", out);
        free(sorted);
    } else {
        fputs("I(", out);
        for (int k = 0; k < 4; k++) {
            if (k > 0) fputs(" ", out);
            printNode(node->child[k], out);
        }
        fputs(")", out);
    }
}

void qtPrint(const QuadNode *node, FILE *out)
{
    if (node == NULL) { fputs("(null)\n", out); return; }
    printNode(node, out);
    fputs("\n", out);
}

/* =====================================================================
 *  YOUR WORK STARTS HERE
 * ===================================================================== */

/* ---------------------------------------------------------------------
 * Task 1 -- qtCreate
 * Make a new, empty LEAF that covers `box` at the given depth.
 *   - all four child pointers are NULL
 *   - the boids list is an empty DynamicArray (use initArray)
 * Return NULL if malloc fails.
 * --------------------------------------------------------------------- */
QuadNode *qtCreate(Box box, int depth)
{
    /* TODO: write this function (see the comment above). */
    QuadNode *node = malloc(sizeof(QuadNode));

    if(node == NULL){
        return NULL;
    }
    node->box = box;
    node->depth = depth;

    for(int i = 0; i < 4; i++){
        node->child[i] = NULL;
    }

   initArray(&node->boids);

     return node;
}

/* ---------------------------------------------------------------------
 * Task 1 -- qtFree
 * Free the node and everything below it, including every DynamicArray.
 * Free the children BEFORE the node itself: once the node is freed you can
 * no longer read its child pointers. qtFree(NULL) must do nothing.
 * --------------------------------------------------------------------- */
void qtFree(QuadNode *node)
{
    /* TODO: write this function (see the comment above). */
   if(node == NULL){
    return;
   }
int i;
   for(i = 0; i<4 ; i++){
    qtFree(node->child[i]);
  
   }
 freeArray(&node->boids);
  free(node);
}

/* ---------------------------------------------------------------------
 * Task 2 -- split (a helper for qtInsert)
 * Turn a full leaf into an internal node:
 *   1. create four children, each a quarter of the box, one level deeper
 *   2. move every boid the leaf was holding down into the right child
 *   3. the node no longer holds boids itself: free its list
 * Return 1 on success, 0 if memory ran out.
 * --------------------------------------------------------------------- */
static int split(QuadNode *node, const Boid flock[])
{
    /* TODO: write this function (see the comment above). */
    float x = node->box.x;
    float y = node->box.y;
    float halfW = node->box.w / 2;
    float halfH = node->box.h / 2;
    Box nw = {x,y,halfW,halfH};
    Box ne = {x+halfW, y , halfW, halfH};
    Box sw = {x , y+halfH ,halfW , halfH};
    Box se = {x+halfW , y+halfH , halfW ,halfH};

    node->child[NW] = qtCreate(nw, node->depth + 1);
    node->child[NE] = qtCreate(ne, node->depth + 1);
    node->child[SW] = qtCreate(sw, node->depth + 1);
    node->child[SE] = qtCreate(se, node->depth + 1);
    
/*control*/
    for(int i = 0; i < 4; i++){
    if(node->child[i] == NULL){

        for(int j = 0; j < 4; j++){
            qtFree(node->child[j]);
            node->child[j] = NULL;
        }

        return 0;
    }
}
for(int i = 0; i<node->boids.size; i++){
    int id = node->boids.data[i];

    /*control*/
    if(qtInsert(node,flock,id) == 0){
 for(int j = 0; j < 4; j++){
            qtFree(node->child[j]);
            node->child[j] = NULL;
        }
        return 0;
    }
}
freeArray(&node->boids);

return 1;
}

/* ---------------------------------------------------------------------
 * Task 2 -- qtInsert
 * Put boid number `id` into the tree below `node`.
 *   - If the boid is not inside node->box, return 0 (use boxOwnsPoint).
 *   - Internal node: insert into the child that owns the boid
 *     (use childIndexFor).
 *   - Leaf with room (fewer than LEAF_CAPACITY boids), or a leaf that is
 *     already MAX_DEPTH deep: append the index.
 *   - Full leaf: split it, then insert the boid again (it now goes into a
 *     child).
 * Return 1 on success.
 * --------------------------------------------------------------------- */
int qtInsert(QuadNode *node, const Boid flock[], int id)
{
    float x = flock[id].x;
    float y = flock[id].y;

    if(!boxOwnsPoint(node->box ,x , y)){
        return 0;
    }
    if(isLeaf(node)){
        if(node->boids.size < LEAF_CAPACITY || node->depth >= MAX_DEPTH){
            append(&node->boids , id);
            return 1;
        }
        
      split(node, flock);
        
    }

        int index = childIndexFor(node ,x,y);
        return qtInsert(node->child[index], flock, id);
       
        
    /* TODO: write this function (see the comment above). */
      /* only stops an "unused" warning; delete this line */
   
}

/* ---------------------------------------------------------------------
 * Task 3 -- qtQuery
 * Append to `found` the index of every boid below `node` that lies inside
 * `square` (use squareContainsPoint). Do not empty `found` first -- the
 * caller does that.
 *   - If node->box does not overlap the square, return immediately: nothing
 *     below this node can be inside the square. This skip is the whole
 *     point of the tree. (use boxesOverlap)
 *   - Leaf: check each of its boids.
 *   - Internal node: search all four children.
 * Never loop over the whole flock here -- use the tree.
 * --------------------------------------------------------------------- */
void qtQuery(const QuadNode *node, const Boid flock[], Box square, DynamicArray *found)
{
    if(!boxesOverlap(node->box ,  square)){
        return;
    }
    else{
        if(!isLeaf(node)){
            for(int i = 0; i<4 ;i++){
                qtQuery(node->child[i] ,flock,square ,found );
            }
        }
        else{
            for(int j = 0; j<node->boids.size ; j++){
                int id = node->boids.data[j];
                float x = flock[id].x;
                float y = flock[id].y;

                if(squareContainsPoint(square , x,y)){
                    append(found,id);
                }
            }
        }
    }
    /* TODO: write this function (see the comment above). */
}

/* ---------------------------------------------------------------------
 * Task 4 -- qtHeight
 * The number of steps on the longest path from this node down to a leaf.
 * A single leaf has height 0. A root whose children are all leaves has
 * height 1.
 * --------------------------------------------------------------------- */
int qtHeight(const QuadNode *node)
{
    if(isLeaf(node)){
        return 0;
    }
    int max = 0;

    for(int i = 0 ; i<4 ; i++){
        int chldHeight = qtHeight(node->child[i]);

        if(chldHeight > max){
        max = chldHeight;
        }

    }
    return max+1;
    /* TODO: write this function (see the comment above). */
   
}

/* ---------------------------------------------------------------------
 * Task 4 -- qtCountNodes
 * How many nodes (leaves and internal nodes) are in this tree?
 * A single leaf counts as 1.
 * --------------------------------------------------------------------- */
int qtCountNodes(const QuadNode *node)
{
    if(isLeaf(node)){
    return 1;
}
int numNode = 1;

for(int i = 0; i<4 ; i++){
numNode += qtCountNodes(node->child[i]);
}
return numNode;
    /* TODO: write this function (see the comment above). */
  
}

/* =====================================================================
 *  TASK 6 -- remove, merge, update in place
 * ===================================================================== */

/* ---------------------------------------------------------------------
 * Task 6 -- qtFindLeaf
 * Return the leaf below `node` that owns the point (x, y), or NULL if the
 * point is outside node->box. Go down with childIndexFor until you reach
 * a leaf.
 * --------------------------------------------------------------------- */
QuadNode *qtFindLeaf(QuadNode *node, float x, float y)
{
    if(node == NULL){
        return NULL;
    }
    if(!boxOwnsPoint(node->box , x, y)){
        return NULL;
    }

    if(isLeaf(node)){
        return node;
    }
   int index = childIndexFor(node , x, y);
   return qtFindLeaf(node->child[index], x, y);
    /* TODO: write this function (see the comment above). */
  
}

/* ---------------------------------------------------------------------
 * Task 6 -- merge (a helper for qtRemove)
 * `node` is internal, its four children are leaves, and together they
 * hold at most LEAF_CAPACITY boids. Turn `node` back into a leaf:
 *   1. give the node a list again (initArray -- split freed it)
 *   2. copy every boid index from the four children into that list
 *   3. free the four children and set the child pointers to NULL
 * This is the opposite of split.
 * --------------------------------------------------------------------- */
static void merge(QuadNode *node)
{
    initArray(&node->boids);

    for(int i = 0; i<4 ; i++){
        for(int j = 0; j<node->child[i]->boids.size; j++ ){
            append(&node->boids ,node->child[i]->boids.data[j]);
        }
    }
    for(int i= 0; i<4 ; i++){
            qtFree(node->child[i]);
            node->child[i] = NULL;
        }
    /* TODO: write this function (see the comment above). */
}

/* ---------------------------------------------------------------------
 * Task 6 -- qtRemove
 * Remove boid number `id`, which was inserted at position (x, y). The
 * position is passed in because the boid may already have moved: the
 * tree can only find it where it was inserted.
 *   - (x, y) not inside node->box: return 0.
 *   - Leaf: find `id` in the list and remove it (order does not matter, so
 *     you can move the last index into its place). Not there: return 0.
 *   - Internal node: remove it from the child that owns (x, y). If that
 *     worked, and now all four children are leaves holding at most
 *     LEAF_CAPACITY boids together, merge them into this node.
 * Return 1 if the boid was removed. Merges can repeat on the way back up:
 * that happens by itself, because every level checks after its child.
 * --------------------------------------------------------------------- */
int qtRemove(QuadNode *node, float x, float y, int id)
{ 
    if(!boxOwnsPoint(node->box, x, y) ){
    return 0;
    }
    if(isLeaf(node)){
        for(int i = 0;i <node->boids.size;i++){
            
            if(id == node->boids.data[i]){
                node->boids.data[i] = node->boids.data[node->boids.size - 1];
                node->boids.size--;
                return 1;
            }
        }
        return 0;
    }
    
        int index = childIndexFor(node , x, y);
        int removed = qtRemove(node->child[index],x,y,id);

        if(!removed){
            return 0;
        }

        int isAllLeaves = 1;
        int total= 0;

        for(int i = 0 ; i<4 ; i++){
           if(!isLeaf(node->child[i])){
           isAllLeaves = 0; 
           break;
           }
           total += node->child[i]->boids.size;
        }

        if(isAllLeaves && total <= LEAF_CAPACITY){
            merge(node);
        }
        return 1;
    /* TODO: write this function (see the comment above). */


}

/* =====================================================================
 *  TASK 7 -- nearest neighbor
 * ===================================================================== */

/* ---------------------------------------------------------------------
 * Task 7 -- qtNearest
 * Look below `node` for the boid closest to (x, y), ignoring boid `skip`
 * (pass -1 to ignore none). *bestDistSq is the squared distance of the best
 * boid found so far; the caller starts it at INFINITY.
 *   - If boxDistanceSq(node->box, x, y) >= *bestDistSq, return -1 at once:
 *     nothing in this box can beat the best so far.
 *   - Leaf: check each boid (except skip); when one is closer than
 *     *bestDistSq, update *bestDistSq and remember its index.
 *   - Internal node: search the child that owns (x, y) FIRST (it usually
 *     holds a close boid, which makes the other skips more likely), then
 *     the other three.
 * Return the index of the closest boid found below this node that beat
 * the starting *bestDistSq, or -1 if none did.
 * --------------------------------------------------------------------- */
int qtNearest(const QuadNode *node, const Boid flock[], float x, float y,
              int skip, float *bestDistSq)
{
      if(boxDistanceSq(node->box, x, y) >= *bestDistSq){
        return -1;
    }
 int bestId = -1;

  if(isLeaf(node)){

    for(int i = 0; i < node->boids.size; i++){
         int id = node->boids.data[i];
         
         if(id == skip){
            continue;
         }
        float dx = flock[id].x - x;
        float dy = flock[id].y - y;
        float distanceSq = dx*dx + dy*dy;
        if(distanceSq < *bestDistSq){
            *bestDistSq = distanceSq;
            bestId = id;
        }
    }
    return bestId;
  }
  int index = childIndexFor(node , x, y);
  bestId = qtNearest(node->child[index] , flock ,x,y,skip,bestDistSq);

   for(int i = 0; i < 4; i++){

        if(i == index){
            continue;
        }

          int result = qtNearest(node->child[i], flock, x, y, skip, bestDistSq);
          if(result != -1){
            bestId = result;
          }
    /* TODO: write this function (see the comment above). */
        }
        return bestId;
}
