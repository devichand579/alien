#include "MetalMath.h"

kernel void editSelectedEntities(
    device Particle* particles [[buffer(0)]],
    device ParticleProperties* properties [[buffer(1)]],
    device float* densities [[buffer(2)]],
    device EnergyParticle* energies [[buffer(3)]],
    device UInt const* objects [[buffer(4)]],
    device UInt const* selectedEnergies [[buffer(5)]],
    constant SelectionEditData& edit [[buffer(6)]],
    uint index [[thread_position_in_grid]])
{
    if (index < edit.objectCount)
    {
        auto object = objects[index];
        if (edit.operation == SELECTION_EDIT_COLOR)
        {
            properties[object].color = edit.value;
        }
        else if (edit.operation == SELECTION_EDIT_VELOCITY)
        {
            particles[object].velocity = edit.velocity;
        }
        else
        {
            auto flag = edit.operation == SELECTION_EDIT_STICKY ? STICKY_PARTICLE
                : edit.operation == SELECTION_EDIT_STATIC ? STATIC_PARTICLE : DETACHED_PARTICLE;
            if (flag == STATIC_PARTICLE && (particles[object].flags & STATIC_PARTICLE) != 0 && edit.value == 0)
            {
                densities[object] = 1.0f;
            }
            particles[object].flags = edit.value != 0 ? particles[object].flags | flag : particles[object].flags & ~flag;
        }
    }
    if (index < edit.energyCount)
    {
        auto energy = selectedEnergies[index];
        if (edit.operation == SELECTION_EDIT_COLOR)
        {
            energies[energy].color = edit.value;
        }
        else if (edit.operation == SELECTION_EDIT_VELOCITY)
        {
            energies[energy].velocity = edit.velocity;
        }
    }
}
