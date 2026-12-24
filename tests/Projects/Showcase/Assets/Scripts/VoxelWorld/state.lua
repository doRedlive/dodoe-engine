-- Minimal shared runtime state between VoxelWorld scripts.
-- Only values that cannot be obtained from engine APIs live here.
return {
    world = nil,
    player = nil,
    target_block_name = nil,
    selected_slot = 1,
    time_name = "DAY",
}
