    // Disconnect cached CPA status handles before releasing any owner keeper.
    // The intersection cache also owns CA status lines.
    void algoplasma_release_status_cycles() const noexcept {
        auto* rep = this->ptr();
        rep->event_slices.clear();
        if (rep->intermediate_slices) rep->intermediate_slices->clear();
        rep->intersection_info_container.reset();
    }
