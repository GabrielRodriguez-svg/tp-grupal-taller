#ifndef __COLLISION_POLICY_H__
#define __COLLISION_POLICY_H__

enum class EntityCollisionPolicy {
    ALL,
    IGNORE_ENEMIES,
    NONE  // Skip entity hitboxes; static and dynamic map obstacles still block movement.
};

#endif  // __COLLSION_POLICY_H__
