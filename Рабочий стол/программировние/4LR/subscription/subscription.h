#include <vector>
#include <string>
#include <vector>

using namespace std;

class Date {
    int day_;
    int mounth_;
    int year_;
    int dayNum_;
public:
    Date(int day, int mounth, int year);
    int day() const { return day_; }
    int mounth() const { return mounth_; }
    int year() const { return year_; }
    int dauNumber() const { return dayNum_; }
};

struct subscriptionData {
    string FIO;
    Date purchase;
    int period;
};

class subscription {
    subscriptionData data_;
public:    
    explicit subscription(subscriptionData data);
    const subscriptionData& data() const noexcept;

    bool wasPurchasedBetween(const Date& from, const Date& to) const;
    bool isExpiredOn(const Date& checkDate) const;
    bool matches(const Date& from, const Date& to, const Date& checkDate) const;
};

vector<size_t> findExpiredOne(const vector<subscription>& subs, size_t begin
                            , size_t end, const Date& from, const Date& to, const Date& check);

vector<size_t> findExpiredParallel(const vector<subscription>& subs, size_t threadCount 
                            , const Date& from, const Date& to, const Date& check);