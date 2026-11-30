#ifndef __RECTANGLE_H__
#define __RECTANGLE_H__

struct Rectangle {
    float width;
    float height;
    float x;
    float y;

    bool intersects(const Rectangle& other) const;
};

inline bool Rectangle::intersects(const Rectangle& other) const {
    return (x < other.x + other.width) && (x + width > other.x) && (y < other.y + other.height) &&
           (y + height > other.y);
}

#endif  // __RECTANGLE_H__
