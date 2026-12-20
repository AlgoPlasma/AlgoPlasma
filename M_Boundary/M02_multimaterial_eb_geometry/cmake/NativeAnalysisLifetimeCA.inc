    // Private project workspace teardown. Every owner is kept alive until all
    // forward caches have been disconnected. No default handle is constructed.
    void algoplasma_release_status_cycles() const noexcept {
        auto* rep = this->ptr();
        rep->vert_line_at_rational_map.clear();
        rep->vert_line_map.clear();
        if (rep->event_coordinates) {
            for (auto& event : *rep->event_coordinates) event.stack.reset();
        }
        rep->sheared_curves.clear();
    }
