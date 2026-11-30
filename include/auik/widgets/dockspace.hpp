#pragma once
#include <acul/type_traits.hpp>
#include <acul/utility.hpp>
#include "../detail/depth.hpp"
#include "detail/dock_tree.hpp"
#include "tabbar.hpp"
#include "window.hpp"

#define AUIK_TAG_DOCKSPACE                 0xADEAAAECu
#define AUIK_TAG_DOCKSPACE_NODE            0xFC263E77u
#define AUIK_TAG_DOCKSPACE_RESIZE_HELPER_V 0xDA69EE34u
#define AUIK_TAG_DOCKSPACE_RESIZE_HELPER_H 0x9FBF83ACu
#define AUIK_TAG_DOCKSPACE_TAB_PANEL       0x44306332u
#define AUIK_DOCKSPACE_TABBAR_ID_BASE      0x84D64482u
#define AUIK_DOCK_NODE_INVALID             0xFFFFFFFFu

namespace auik
{
    class Dockspace;
    struct DockspaceStreamAccess;

    struct DockspaceContext
    {
        acul::vector<Dockspace *> docks;
        Window *drag_window = nullptr;
        detail::GlobalDepthAllocation drag_depth;
        bool drag_zones_enabled = false;
        bool drag_zones_dirty = false;
    };

    AUIK_EXPORT DockspaceContext *get_dockspace_context();
    AUIK_EXPORT void destroy_dockspace_context();
    AUIK_EXPORT void register_dockspace(Dockspace *dockspace);
    AUIK_EXPORT void unregister_dockspace(Dockspace *dockspace);
    AUIK_EXPORT void enable_dockspace_drag_zones(Window *window);
    AUIK_EXPORT void disable_dockspace_drag_zones(Window *window, const char *reason = nullptr);

    struct DockspaceResizeFlagBits
    {
        enum enum_type : u32
        {
            none = 0x0,
            resize_helper_x = 0x2,
            resize_helper_y = 0x4,
            visible_resize_helper_x = 0x8,
            visible_resize_helper_y = 0x10,
            resize_helper = resize_helper_x | resize_helper_y,
            visible_resize_helper = visible_resize_helper_x | visible_resize_helper_y
        };
        using flag_bitmask = acul::true_type;
    };
    using DockspaceResizeFlags = acul::flags<DockspaceResizeFlagBits>;

    struct DockspaceFlagBits
    {
        enum enum_type : u32
        {
            none = 0x0,
            docking = 0x1,
            tabpanel = 0x2,
            collapse = 0x4
        };
        using flag_bitmask = acul::true_type;
    };
    using DockspaceFlags = acul::flags<DockspaceFlagBits>;

    using DockNodeID = u32;

    struct DockNodeSettings
    {
        DockspaceResizeFlags flags =
            DockspaceResizeFlagBits::resize_helper | DockspaceResizeFlagBits::visible_resize_helper;
        TabbarFlags tabbar_flags = TabbarFlagBits::movable;
        bool tabpanel = true;
    };

    inline DockNodeSettings
    make_dockspace_settings(DockspaceResizeFlags flags = DockspaceResizeFlagBits::resize_helper |
                                                         DockspaceResizeFlagBits::visible_resize_helper,
                            TabbarFlags tabbar_flags = TabbarFlagBits::movable, bool tabpanel = true)
    {
        DockNodeSettings settings{};
        settings.flags = flags;
        settings.tabbar_flags = tabbar_flags;
        settings.tabpanel = tabpanel;
        return settings;
    }

    class Dockspace final : public Widget, public umbf::Block
    {
        friend struct DockspaceStreamAccess;

    public:
        // The window is attached to the root. The source leaf may already be gone.
        void on_tab_undock(acul::unique_function<void(Window *)> callback) { _on_tab_undock = acul::move(callback); }

        using PFN_on_node_attach = acul::unique_function<void(DockNodeID, auik::Block &, Tabbar &)>;
        using PFN_on_tab_attach = acul::unique_function<void(DockNodeID, Window *)>;
        void on_node_attach(PFN_on_node_attach callback) { _on_node_attach = acul::move(callback); }
        void on_tab_attach(PFN_on_tab_attach callback) { _on_tab_attach = acul::move(callback); }
        using PFN_on_tab_switched = acul::unique_function<void(DockNodeID, Window *, Window *)>;
        void on_tab_switched(PFN_on_tab_switched callback) { _on_tab_switched = acul::move(callback); }

        AUIK_EXPORT explicit Dockspace(u32 id, WidgetFlags widget_flags);
        AUIK_EXPORT ~Dockspace() override;

        DockNodeID root_node() const { return 0u; }
        AUIK_EXPORT DockNodeID create_split(DockNodeID parent, amal::axis axis,
                                            DockNodeSettings settings = DockNodeSettings{});
        AUIK_EXPORT DockNodeID create_leaf(DockNodeID parent, DockNodeSettings settings = DockNodeSettings{});
        AUIK_EXPORT void set_split_axis(DockNodeID node, amal::axis axis);
        AUIK_EXPORT void set_node_settings(DockNodeID node, DockNodeSettings settings);
        AUIK_EXPORT void set_new_node_settings(DockNodeSettings settings);
        DockspaceFlags policy_flags() const { return _policy_flags; }
        AUIK_EXPORT void set_policy_flags(DockspaceFlags flags);
        AUIK_EXPORT void set_docking_enabled(bool enabled);
        AUIK_EXPORT void set_tabpanel_enabled(bool enabled);
        AUIK_EXPORT void update_drag_zones();
        AUIK_EXPORT void add_window(DockNodeID node, Window *window);
        AUIK_EXPORT bool dock_drag_window_to_tab_panel(Window *window, DockNodeID node);
        AUIK_EXPORT void undock_window(DockNodeID node, Window *window);
        AUIK_EXPORT void close_window(DockNodeID node, Window *window);
        AUIK_EXPORT void close_group(DockNodeID node);
        AUIK_EXPORT bool node_collapsed(DockNodeID node) const;
        AUIK_EXPORT void set_node_collapsed(DockNodeID node, bool collapsed);
        AUIK_EXPORT void clear_windows(DockNodeID node);
        AUIK_EXPORT void clear();

        AUIK_EXPORT StyleUpdateFlags update_style() override;
        AUIK_EXPORT void update_layout_min_size_force() override;
        AUIK_EXPORT void update_layout(bool min_size_known) override;
        AUIK_EXPORT void translate(const amal::vec2 &delta) override;
        AUIK_EXPORT void reset_clip_rect_records() override;
        AUIK_EXPORT void rebuild_clip_rects() override;
        AUIK_EXPORT void reset_draw_records() override;
        AUIK_EXPORT void invalidate_style() override;
        AUIK_EXPORT bool update_locale() override;
        AUIK_EXPORT u32 get_depth_requirement() const override;
        AUIK_EXPORT void update_depth(const amal::vec2 &depth_range) override;
        AUIK_EXPORT void back_hit_depth() override;
        AUIK_EXPORT void restore_hit_depth() override;
        AUIK_EXPORT void draw(DrawCtx &ctx) override;
        AUIK_EXPORT void on_hover(HoverState state) override;
        AUIK_EXPORT void on_click(MouseKey key, KeyPressState state, u32 click_count) override;
        AUIK_EXPORT void on_drag(const amal::vec2 &delta, KeyPressState state) override;
        AUIK_EXPORT void on_drop(ElementID drag_id, ElementID drop_id) override;
        AUIK_EXPORT void on_attach() override;
        AUIK_EXPORT void on_detach() override;
        bool accepts_drop(ElementID source, ElementID hit) const override { return accepts_drag_hover(source, hit); }
        AUIK_EXPORT bool accepts_drag_hover(ElementID drag_id, ElementID hover_id) const override;
        u16 content_clip_id() const override { return clip_id(); }
        amal::vec4 get_content_clip_rect() const override { return get_clip_rect(clip_id()); }
        virtual u32 signature() const noexcept override { return AUIK_TAG_DOCKSPACE; }
        umbf::Block *as_snapshot_block() noexcept override { return this; }

    private:
        acul::unique_function<void(Window *)> _on_tab_undock;
        PFN_on_node_attach _on_node_attach;
        PFN_on_tab_attach _on_tab_attach;
        PFN_on_tab_switched _on_tab_switched;

        struct Node
        {
            DockNodeSettings settings{};
            amal::axis axis = amal::axis::x;
            DockNodeID parent = AUIK_DOCK_NODE_INVALID;
            acul::vector<DockNodeID> children;
            acul::vector<Window *> windows;
            acul::vector<amal::rect> undocked_bounds;
            Tabbar *tabbar = nullptr;
            auik::Block *header = nullptr;
            detail::RectData tab_panel_rect{};
            DrawDataID tab_panel_draw{};
            DrawDataID rounded_mask_draw{};
            amal::rect bounds{};
            amal::rect content_bounds{};
            amal::vec2 requested_size{0.0f, 0.0f};
            amal::vec2 required_size{0.0f, 0.0f};
            amal::vec2 resize_min_size{0.0f, 0.0f};
            size_t active_window_index = static_cast<size_t>(-1);
            bool record_active_window = false;
            bool content_collapsed = false;
            f32 expanded_height = 0.0f;
        };

        struct ResizeHelperVisual
        {
            detail::RectData rect{};
            detail::RectData hit_rect{};
            DrawDataID draw{};
            DrawDataID hit_draw{};
            DockNodeID parent = AUIK_DOCK_NODE_INVALID;
            u32 before_child = 0;
            u32 after_child = 0;
            amal::axis axis = amal::axis::x;
            bool visible = false;
            bool interactive = false;
            bool drop_zone = false;
            bool draw_in_overlay = false;
        };

        Node *get_node(DockNodeID node);
        const Node *get_node(DockNodeID node) const;
        DockNodeID create_node(DockNodeID parent, bool split, DockNodeSettings settings,
                               size_t position = static_cast<size_t>(-1));
        void clear_node_windows(Node &node, Window *retained = nullptr);
        void clear_node_chrome(Node &node);
        void attach_window(Window *window);
        void detach_window(Window *window, const amal::rect *undocked_bounds = nullptr);
        Window *active_window(Node &node);
        f32 preserved_node_size(const Node &node, amal::axis axis) const;
        Window *extract_window(Node &node, Window *window, amal::rect *out_undocked_bounds = nullptr);
        void remove_empty_node(DockNodeID node);
        void notify_tab_switched(DockNodeID id, Node &node, Window *previous);
        bool needs_node_tab_panel(const Node &node) const;
        amal::vec2 measure_node(DockNodeID node);
        void layout_node(DockNodeID node, const amal::rect &bounds);
        void layout_leaf_window(Node &node, Window *window);
        void layout_leaf_window_fast(Node &node, Window *window);
        void sync_node_window_visibility(Node &node);
        bool prepare_active_window(Node &node, bool force_record, bool record_pass);
        bool sync_active_windows(DockNodeID node, bool record_pass);
        void sync_node_tabbar(DockNodeID node_id, Node &node);
        bool initialize_node_width(DockNodeID node);
        bool is_tabbar_drag_escape(Tabbar *tabbar, u32 element_id) const;
        void handle_tabbar_changed(DockNodeID node_id, TabbarChangeReason reason);
        void handle_tabbar_click(DockNodeID node_id, ClickEvent &event);
        bool handle_tabbar_drag_escape(DockNodeID node_id, u32 element_id);
        size_t selected_window_index(const Node &node) const;
        bool resize_helper_accepts_drop(const ResizeHelperVisual &helper) const;
        bool docking_enabled() const { return _policy_flags & DockspaceFlagBits::docking; }
        bool tabpanel_enabled() const { return _policy_flags & DockspaceFlagBits::tabpanel; }
        size_t begin_resize_helpers();
        amal::rect add_resize_helper(DockNodeID parent, size_t before_child, size_t after_child, amal::axis axis,
                                     const amal::rect &bounds, bool visible, bool interactive, bool drop_zone = false,
                                     const amal::rect *hit_bounds = nullptr);
        void sync_drag_zone_helpers(bool enabled, bool dirty);
        void add_root_drop_helpers();
        void add_vertical_drop_helpers(DockNodeID node);
        void draw_resize_helpers(DrawCtx &ctx);
        void draw_node_tab_panel(DrawCtx &ctx, DockNodeID node_id, Node &node);
        void draw_node(DrawCtx &ctx, DockNodeID node);
        void draw_surfaces(DrawCtx &ctx);
        void draw_node_mask(DrawCtx &ctx, Node &node);
        void clear_node_mask(Node &node);
        ResizeHelperVisual *resize_helper_from_element(u32 element_id);
        const ResizeHelperVisual *resize_helper_from_element(u32 element_id) const;
        void update_layout_sync(bool force_record = false, bool min_size_known = false);
        void restore_node_height(Node &node);

        detail::DockTree<Node> _tree;
        acul::vector<ResizeHelperVisual> _resize_helpers;
        acul::vector<f32> _resize_basis;
        size_t _resize_helper_count = 0u;
        size_t _resizing_helper = static_cast<size_t>(-1);
        amal::vec2 _resize_drag_accum{0.0f, 0.0f};
        f32 _resize_helper_depth = 0.0f;
        f32 _tab_panel_depth = 0.0f;
        amal::vec2 _tabbar_depth_range{0.0f, 0.0f};
        bool _drag_zones_dirty = true;
        DockspaceFlags _policy_flags{DockspaceFlagBits::docking | DockspaceFlagBits::tabpanel};
        acul::vector<DrawDataID> _surface_draws;
        StyleSelector _surface_style{Theme::STYLE_ID_INVALID, AUIK_STYLE_TAG_DOCKSPACE};
        StyleSelector _leaf_style{Theme::STYLE_ID_INVALID, AUIK_STYLE_TAG_DOCKSPACE_NODE};
        StyleSelector _resize_helper_style{Theme::STYLE_ID_INVALID, AUIK_STYLE_TAG_DOCKSPACE_RESIZE_HELPER};
        StyleSelector _resize_helper_drag_style{Theme::STYLE_ID_INVALID, AUIK_STYLE_TAG_DOCKSPACE_RESIZE_HELPER_DRAG};
        StyleSelector _tab_panel_style{Theme::STYLE_ID_INVALID, AUIK_STYLE_TAG_DOCK_NODE_TAB_PANEL};
        DockNodeSettings _new_node_settings{};
    };

    inline Dockspace *make_dockspace(u32 id)
    {
        return acul::alloc<Dockspace>(id, WidgetFlagBits::visible | WidgetFlagBits::attachable |
                                              WidgetFlagBits::hittable | WidgetFlagBits::cache_snapshot);
    }

    inline Window *make_dock_window(u32 id, StringView title = "", const amal::rect &bounds = {})
    {
        auto *window = make_decorated_window(id, title, bounds);
        window->window_flags |= WindowFlagBits::docked;
        return window;
    }

    namespace streams
    {
        extern AUIK_EXPORT const umbf::registry::BlockStream dockspace;
    }
} // namespace auik
