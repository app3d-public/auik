#pragma once

#include "widgets/widget.hpp"

namespace auik
{
    inline Widget *resolve_drop_target(Widget *hit, ElementID source, ElementID hit_id)
    {
        for (auto *target = hit; target; target = target->parent())
        {
            if (target->has_event_handler(EventFlagBits::drop) && target->accepts_drop(source, hit_id)) return target;
            if (!(target->widget_flags & WidgetFlagBits::forward_drop_to_parent)) break;
        }
        return nullptr;
    }
} // namespace auik
