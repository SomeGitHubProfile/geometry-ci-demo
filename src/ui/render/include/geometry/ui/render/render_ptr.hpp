#pragma once

#include <QPointer>
#include <QWidget>

namespace geometry::ui::render {
    template<typename Derived, typename Base>
    concept DeletableByPointer = std::same_as<std::remove_cv_t<Derived>, std::remove_cv_t<Base>> || std::derived_from<Derived, Base> && std::has_virtual_destructor_v<Base>;

    template<std::derived_from<QWidget> BaseWidget, typename BaseRender>
    class RenderPtr {
    public:
        using BaseWidgetType = BaseWidget;
        using BaseRenderType = BaseRender;

    protected:
        QPointer<BaseWidget> widget_{};
        BaseRender* render_{};

        template<std::derived_from<BaseWidget> Widget, std::derived_from<BaseRender> Render>
        constexpr RenderPtr(Widget* widget, Render* render) : widget_{widget}, render_{render} {}

        RenderPtr(const RenderPtr&) noexcept = default;
        RenderPtr(RenderPtr&& rhs) noexcept : widget_{std::move(rhs.widget_)}, render_{std::exchange(rhs.render_, nullptr)} {}

        RenderPtr& operator=(const RenderPtr&) noexcept = default;
        RenderPtr& operator=(RenderPtr&& rhs) noexcept {
            if (this == &rhs) {
                return *this;
            }

            widget_ = std::move(rhs.widget_);
            render_ = std::exchange(rhs.render_, nullptr);
            return *this;
        }

    public:
        virtual ~RenderPtr() = default;

        virtual void clear() noexcept {
            widget_.clear();
            render_ = nullptr;
        }

        BaseWidget* widget() noexcept {
            return widget_.get();
        }

        const BaseWidget* widget() const noexcept {
            return widget_.get();
        }

        virtual BaseRender* render() noexcept {
            return render_;
        }

        virtual const BaseRender* render() const noexcept {
            return render_;
        }

        BaseRender* operator->() noexcept {
            return render();
        }

        const BaseRender* operator->() const noexcept {
            return render();
        }
    };

    template<std::derived_from<QWidget> BaseWidget, typename BaseRender>
    class RenderWeakPtr final : public RenderPtr<BaseWidget, BaseRender> {
    public:
        template<typename T> requires std::derived_from<T, BaseWidget> && std::derived_from<T, BaseRender>
        constexpr explicit RenderWeakPtr(T* ptr) : RenderPtr<BaseWidget, BaseRender>{ptr, ptr} {}

        RenderWeakPtr(const RenderWeakPtr&) noexcept = default;
        RenderWeakPtr(RenderWeakPtr&&) noexcept = default;

        RenderWeakPtr& operator=(const RenderWeakPtr&) noexcept = default;
        RenderWeakPtr& operator=(RenderWeakPtr&&) noexcept = default;

        BaseRender* render() noexcept override {
            return this->widget_.isNull() ? nullptr : this->render_;
        }

        const BaseRender* render() const noexcept override {
            return this->widget_.isNull() ? nullptr : this->render_;
        }
    };

    template<std::derived_from<QWidget> BaseWidget, typename BaseRender>
    class RenderWeakUniquePtr final : public RenderPtr<BaseWidget, BaseRender> {
        void clear_render() noexcept {
            if (!this->render_) {
                return;
            }
            delete std::exchange(this->render_, nullptr);
        }

    public:
        template<std::derived_from<BaseWidget> Widget, DeletableByPointer<BaseRender> Render>
        constexpr explicit RenderWeakUniquePtr(Widget* widget, Render* render) : RenderPtr<BaseWidget, BaseRender>{widget, render} {}

        RenderWeakUniquePtr(const RenderWeakUniquePtr&) = delete;
        RenderWeakUniquePtr(RenderWeakUniquePtr&&) noexcept = default;

        RenderWeakUniquePtr& operator=(const RenderWeakUniquePtr&) = delete;
        RenderWeakUniquePtr& operator=(RenderWeakUniquePtr&& rhs) noexcept {
            if (this == &rhs) {
                return *this;
            }

            clear_render();
            RenderPtr<BaseWidget, BaseRender>::operator=(std::move(rhs));
            return *this;
        }

        void clear() noexcept override {
            clear_render();
            RenderPtr<BaseWidget, BaseRender>::clear();
        }

        ~RenderWeakUniquePtr() override {
            clear_render();
        }
    };

    template<std::derived_from<QWidget> BaseWidget, typename BaseRender>
    using URenderPtr = std::unique_ptr<RenderPtr<BaseWidget, BaseRender>>;

    template<std::derived_from<QWidget> BaseWidget, typename BaseRender>
    using URenderWeakPtr = std::unique_ptr<RenderWeakPtr<BaseWidget, BaseRender>>;

    template<std::derived_from<QWidget> BaseWidget, typename BaseRender>
    using URenderWeakUniquePtr = std::unique_ptr<RenderWeakUniquePtr<BaseWidget, BaseRender>>;

    template<typename BaseRender>
    using QWRenderPtr = RenderPtr<QWidget, BaseRender>;

    template<typename BaseRender>
    using QWRenderWeakPtr = RenderWeakPtr<QWidget, BaseRender>;

    template<typename BaseRender>
    using QWRenderWeakUniquePtr = RenderWeakUniquePtr<QWidget, BaseRender>;

    template<typename BaseRender>
    using UQWRenderPtr = URenderPtr<QWidget, BaseRender>;

    template<typename BaseRender>
    using UQWRenderWeakPtr = URenderWeakPtr<QWidget, BaseRender>;

    template<typename BaseRender>
    using UQWRenderWeakUniquePtr = URenderWeakUniquePtr<QWidget, BaseRender>;
}
