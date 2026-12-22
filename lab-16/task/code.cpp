#include <cassert>
#include <fcntl.h>
#include <io.h>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

struct MemoryStats {
    int entriesCreated = 0;
    int entriesDestroyed = 0;
    int exportsCreated = 0;
    int exportsDestroyed = 0;
};

MemoryStats& memStats() {
    static MemoryStats s;
    return s;
}

void resetMemStats() {
    memStats() = MemoryStats{};
}

class PortfolioEntry {
public:
    explicit PortfolioEntry(std::wstring id) : id_(std::move(id)) {
        ++memStats().entriesCreated;
    }

    ~PortfolioEntry() {
        ++memStats().entriesDestroyed;
    }

    PortfolioEntry(const PortfolioEntry&) = delete;
    PortfolioEntry& operator=(const PortfolioEntry&) = delete;

    const std::wstring& id() const { return id_; }

private:
    std::wstring id_;
};

class ExportJob {
public:
    explicit ExportJob(std::wstring targetId) : targetId_(std::move(targetId)) {
        ++memStats().exportsCreated;
    }

    ~ExportJob() {
        ++memStats().exportsDestroyed;
    }

    ExportJob(const ExportJob&) = delete;
    ExportJob& operator=(const ExportJob&) = delete;

    const std::wstring& targetId() const { return targetId_; }

private:
    std::wstring targetId_;
};

class ExportRegistry {
public:
    void registerJob(std::unique_ptr<ExportJob> job) {
        if (job) {
            jobs_.push_back(std::move(job));
        }
    }

    bool cancelJob(const std::wstring& targetId) {
        for (auto& job : jobs_) {
            if (job && job->targetId() == targetId) {
                job.reset();
                return true;
            }
        }
        return false;
    }

    std::size_t activeCount() const {
        std::size_t count = 0;
        for (const auto& job : jobs_) {
            if (job) {
                ++count;
            }
        }
        return count;
    }

private:
    std::vector<std::unique_ptr<ExportJob>> jobs_;
};

std::wstring readSubscriber(const std::weak_ptr<PortfolioEntry>& subscriber) {
    auto locked = subscriber.lock();
    if (!locked) {
        return L"<expired>";
    }
    return locked->id();
}

void runTests() {
    resetMemStats();
    {
        auto catalog = std::make_shared<PortfolioEntry>(L"P-07");
        std::weak_ptr<PortfolioEntry> subscriber = catalog;
        assert(catalog.use_count() == 1);

        auto gallery = catalog;
        assert(catalog.use_count() == 2);
        assert(readSubscriber(subscriber) == L"P-07");

        gallery.reset();
        assert(catalog.use_count() == 1);
        assert(readSubscriber(subscriber) == L"P-07");

        catalog.reset();
        assert(subscriber.expired());
        assert(readSubscriber(subscriber) == L"<expired>");
    }
    assert(memStats().entriesCreated == 1);
    assert(memStats().entriesDestroyed == 1);

    resetMemStats();
    {
        auto catalog = std::make_shared<PortfolioEntry>(L"P-07");
        std::weak_ptr<PortfolioEntry> subscriber = catalog;
        auto gallery = catalog;
        assert(gallery.use_count() == 2);

        catalog.reset();
        assert(gallery.use_count() == 1);
        assert(readSubscriber(subscriber) == L"P-07");

        gallery.reset();
        assert(subscriber.expired());
        assert(readSubscriber(subscriber) == L"<expired>");
    }
    assert(memStats().entriesCreated == 1);
    assert(memStats().entriesDestroyed == 1);

    resetMemStats();
    {
        ExportRegistry registry;
        auto job = std::make_unique<ExportJob>(L"P-07");
        registry.registerJob(std::move(job));
        assert(job == nullptr);
        assert(registry.activeCount() == 1);
        assert(memStats().exportsDestroyed == 0);

        assert(registry.cancelJob(L"P-07"));
        assert(registry.activeCount() == 0);
        assert(memStats().exportsDestroyed == 1);
    }
    assert(memStats().exportsCreated == memStats().exportsDestroyed);
}

int main() {
    _setmode(_fileno(stdout), _O_U16TEXT);

    runTests();
    std::wcout << L"Lab 16: all unit tests passed!\n\n";

    resetMemStats();
    {
        auto catalog = std::make_shared<PortfolioEntry>(L"P-07");
        std::weak_ptr<PortfolioEntry> subscriber = catalog;
        auto gallery = catalog;

        std::wcout << L"Forward start use_count: " << catalog.use_count()
                   << L" | sub: " << readSubscriber(subscriber) << L"\n";

        gallery.reset();
        std::wcout << L"After gallery reset use_count: " << catalog.use_count()
                   << L" | sub: " << readSubscriber(subscriber) << L"\n";

        catalog.reset();
        std::wcout << L"After catalog reset | sub: " << readSubscriber(subscriber) << L"\n";
    }

    ExportRegistry registry;
    registry.registerJob(std::make_unique<ExportJob>(L"P-07"));
    std::wcout << L"Export active before cancel: " << registry.activeCount() << L"\n";
    registry.cancelJob(L"P-07");
    std::wcout << L"Export active after cancel: " << registry.activeCount()
               << L" | destroyed: " << memStats().exportsDestroyed << L"\n";

    return 0;
}
