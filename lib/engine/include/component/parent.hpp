#pragma once
#include <cstdint>
namespace gill {
    using Entity = uint32_t;

    namespace comp {
        struct ParentComponent {
            Entity parentEntity;

            void SetParent(Entity parentEntity) {
                this->parentEntity = parentEntity;
            }
        };
    }
}