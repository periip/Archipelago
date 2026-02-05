/*
* @Brief calculates if two boxes overlap eachother via AABB
* 
* @param box_a a size-4 array of floats describing top, bottom, left, right of the first box
* @param box_b a size-4 array of floats describing top, bottom, left, right of the second box
* 
* TO DISCUSS: is positive y downwards
*/
bool collision_AABB(float box_a[], float box_b[]) {
    float top_a = box_a[0];
    float top_b = box_b[0];

    float bot_a = box_a[1];
    float bot_b = box_b[1];

    float left_a = box_a[2];
    float left_b = box_b[2];

    float right_a = box_a[3];
    float right_b = box_b[3];

    return ((left_a <= right_b && right_a >= left_b) &&
            (top_a >= bot_b && bot_a <= top_b));
}
