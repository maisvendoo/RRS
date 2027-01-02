#pragma once
#ifndef UPDATE_STATISTICS_HANDLER_H
#define UPDATE_STATISTICS_HANDLER_H

#include <vsg/commands/Draw.h>
#include <vsg/commands/DrawIndexed.h>
#include <vsg/core/Inherit.h>
#include <vsg/core/Visitor.h>
#include <vsg/nodes/VertexDraw.h>
#include <vsg/nodes/VertexIndexDraw.h>
#include <chrono>

//------------------------------------------------------------------------------
//
//------------------------------------------------------------------------------
class UpdateStatisticsHandler final : public vsg::Inherit<vsg::Visitor, UpdateStatisticsHandler>
{
public:
    UpdateStatisticsHandler();

    void apply(vsg::FrameEvent& frame) override;

    void apply(vsg::VertexDraw& vd) override
    {
        _prev.drawCalls++;
        _prev.totalVertices += static_cast<uint64_t>(vd.vertexCount) * vd.instanceCount;
        _prev.instances += vd.instanceCount;
        ++_prev.vtDraw;
    }

    void apply(vsg::VertexIndexDraw& vid) override
    {
        _prev.drawCalls++;
        _prev.totalVertices += static_cast<uint64_t>(vid.indexCount) * vid.instanceCount;
        _prev.instances += vid.instanceCount;
        ++_prev.vtidDraw;
        if (vid.instanceCount == 1) {
            ++_prev.uniqueDraws;
        }
    }

    void apply(vsg::Draw& d) override
    {
        _prev.drawCalls++;
        _prev.totalVertices += static_cast<uint64_t>(d.vertexCount) * d.instanceCount;
        _prev.instances += d.instanceCount;
        ++_prev.draw;
    }

    void apply(vsg::DrawIndexed& di) override
    {
        _prev.drawCalls++;
        _prev.totalVertices += static_cast<uint64_t>(di.indexCount) * di.instanceCount;
        _prev.instances += di.instanceCount;
        ++_prev.idxDraw;
    }

    void apply(vsg::Node& node) override
    {
        node.traverse(*this);
    }

    double getAverageFPS() const noexcept;
    double getLowestFPS() const noexcept;

    struct DrawInfo
    {
        uint32_t vtDraw{0}, vtidDraw{0}, draw{0}, idxDraw{0};

        uint32_t drawCalls = 0;
        uint64_t totalVertices = 0; // or processed indices
        uint32_t instances = 0;
        uint64_t uniqueDraws = 0;
    };

    [[nodiscard]] auto getDrawCalls() const -> const DrawInfo&
    {
        return _cur;
    }

private:
    double average_FPS = 0.0;
    double lowest_FPS = 0.0;

    DrawInfo _cur, _prev;

    static constexpr uint8_t FRAME_ARRAY_SIZE = 250;
    uint8_t frame_index = 0;
    std::array<std::chrono::steady_clock::time_point, FRAME_ARRAY_SIZE> frames_timepoints;
    std::array<double, FRAME_ARRAY_SIZE> frames_FPS;
};

#endif // UPDATE_STATISTICS_HANDLER_H
