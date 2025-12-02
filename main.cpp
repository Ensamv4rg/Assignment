#include <iostream>
#include <string>
#include <fstream>
#include <map>
#include <algorithm>
#include <vector>
#include <ctime>
#include <chrono>
#include <tuple>
#include <list>
#include <memory>
#include <stack>
#include <variant>
#include <deque>
#include <thread>
#include <set>
#include <optional>

#include <ftxui/dom/elements.hpp>
#include <ftxui/component/component.hpp>
#include <ftxui/component/component_base.hpp>
#include <ftxui/component/component_options.hpp>
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/util/ref.hpp>


using namespace std;
using namespace ftxui; 



//The Frontend Aspects of the code (FXTUI Layouts and such) where largely handled by AI (however, execution, COncept and starting points were handled by Me). However, the logic, The flow, choice of data structures, pointers and others were lartgely handled by me and Only AI-Assisted where stated.

time_t GetCurrentTime()
{
    auto now = chrono::system_clock::now();
    return chrono::system_clock::to_time_t(now);
}

tuple<string*, int> splitString(const string& word, char delimiter)
{//FUnction was written by me
    int delimiterCount = count(word.begin(), word.end(), delimiter);
    if (delimiterCount < 0) 
        return {nullptr, 0};

    int arrayLength = delimiterCount + 1;
    string* arr = new string[arrayLength];

    size_t start = 0;
    for (int i = 0; i < arrayLength; ++i)
    {
        size_t index = word.find(delimiter, start);
        if (index == string::npos)
        {
            arr[i] = word.substr(start);
            break;
        }
        arr[i] = word.substr(start, index - start);
        start = index + 1;
    }

    return {arr, arrayLength};
}

string joinList(const list<string>& lst, const string& separator = ", ") {
    //AI-Generated Function
    if (lst.empty()) return "(none)";
    stringstream ss;
    for (auto it = lst.begin(); it != lst.end(); ++it) {
        ss << *it;
        if (next(it) != lst.end())
            ss << separator;
    }
    return ss.str();
}

enum DeliveryStatus
{
    Pending = 0,AssignedToVehicle=1,Shipped=2,Delivered = 3
};


class Parcel
{ //Class was made and designed by Me
private:
    string ParcelId;
    string Sender;
    string Recipient;
    string address;
    int deliveryPriority;      
    float weight;
    DeliveryStatus packageStatus;
    time_t DateCreated;

public:
    int DataOperationIndex;

    Parcel(string ParcelId, string Sender, string Recipient, string Address,
           float weight, int priority, time_t dateCreated = GetCurrentTime(),
           DeliveryStatus packStatus = Pending)
        : ParcelId(move(ParcelId)), Sender(move(Sender)),
          Recipient(move(Recipient)), address(move(Address)),
          deliveryPriority(priority), weight(weight),
          packageStatus(packStatus), DateCreated(dateCreated)
    {}

    // Getters
    string getId() const { return ParcelId; }
    string getSender() const { return Sender; }
    string getRecipient() const { return Recipient; }
    string getAddress() const { return address; }
    int getPriority() const { return deliveryPriority; }
    float getWeight() const { return weight; }
    DeliveryStatus getDeliveryStatus() const { return packageStatus; }
    string getReadableDeliveryStatus() const{
        string displayDeliveryStat;
        switch (packageStatus)
        {
            case Pending: displayDeliveryStat = "Pending"; break;
            case Shipped: displayDeliveryStat = "Shipped"; break;
            case Delivered: displayDeliveryStat = "Delivered"; break;
            case AssignedToVehicle: displayDeliveryStat = "Assigned To Vehicle"; break;
        }
        return displayDeliveryStat;
    }
    time_t getDateCreated() const { return DateCreated; }

    // Setters
    void setSender(const string& s) { Sender = s; }
    void setRecipient(const string& r) { Recipient = r; }
    void setAddress(const string& a) { address = a; }
    void setPriority(int p) { deliveryPriority = p; }
    void setWeight(float w) { weight = w; }
    void setDeliveryStatus(DeliveryStatus status) { packageStatus = status; }
    

    string displayInformation() const
    {
        string displayDeliveryStat;
        switch (packageStatus)
        {
            case Pending: displayDeliveryStat = "Pending"; break;
            case Shipped: displayDeliveryStat = "Shipped"; break;
            case Delivered: displayDeliveryStat = "Delivered"; break;
            case AssignedToVehicle: displayDeliveryStat = "Assigned To Vehicle"; break;
        }

        tm tmBuf = *localtime(&DateCreated);
        char buf[64];
        strftime(buf, sizeof(buf), "%c", &tmBuf);

        string info = "Parcel Id: " + ParcelId +
                      "\n Sender: " + Sender +
                      "\n Recipient: " + Recipient +
                      "\n Address: " + address +
                      "\n Weight: " + to_string(weight) +
                      "\n Priority: " + to_string(deliveryPriority) +
                      "\n DeliveryStatus: " + displayDeliveryStat +
                      "\n DateCreated: " + string(buf);
        return info;
    }
};


enum DataOperationType { Add, Remove, Update };
enum updateFields { SenderF, RecipientF, AddressF, WeightF, PriorityF, StatusF };
enum DataOperationResult { Success, IDAlreadyPresent, IDNotFound, SystemException, OutOfBounds , InvalidUpdate};


using UpdateValue = variant<string, int, float, DeliveryStatus>;


struct update
{//Made and designed by Me
    updateFields targetField;
    UpdateValue PrevData;
    UpdateValue NewData;

    update(updateFields targetField, UpdateValue newValue)
        : targetField(targetField), NewData(move(newValue)) {}
};


struct DataOperation
{//Made and designed by Me
    DataOperationType operationType;
    unique_ptr<Parcel> parcelData; //This would be used for add or remove operations     
    vector<update> updateData;//This would be used for update operations          
    list<unique_ptr<Parcel>>::iterator location; //Stores the iterator of the next element so this can be reinserted back into the right slot
    
    DataOperation(DataOperationType op, unique_ptr<Parcel> p, list<unique_ptr<Parcel>>::iterator loc)
        : operationType(op), parcelData(move(p)), location(loc) {}

    
    DataOperation(DataOperationType op, vector<update> updates, list<unique_ptr<Parcel>>::iterator loc)
        : operationType(op), updateData(move(updates)), location(loc) {}

    
    DataOperation(DataOperationType op, nullptr_t, list<unique_ptr<Parcel>>::iterator loc)
        : operationType(op), parcelData(nullptr), location(loc) {}
};


class TextBasedStorage
{//Class designed and made by Me
private:
    string filename = "Database.xls";
    bool initialized = false;

    map<string, list<unique_ptr<Parcel>>::iterator> IndexTable; //This is for quick lookups rather than going through the entire list everytime
    

    stack<DataOperation> undoStack;
    stack<DataOperation> redoStack;

    int recordCount = 0;
    

public:
    list<unique_ptr<Parcel>> ListStorage;
    int IdCount = 0; //Use this to avoid ID clashes
    TextBasedStorage()
    {
        ifstream datastore(filename);
        if (!datastore)
        {
            //cout << "Failed to initialize text-database (file not found). New database will be used." << endl;
            
            initialized = true;
            return;
        }
        else
        {
            //cout << "Initializing DataStore from file: " << filename << endl;
            LoadDoc(datastore);
            //cout << "Loading completed. Records loaded: " << (recordCount) << endl;
            if (!ListStorage.empty())
                //cout << ListStorage.front()->displayInformation() << endl;
            initialized = true;
        }
    }

    void LoadDoc(ifstream& document)
    {
        string line;
        int index = 0;
        while (getline(document, line))
        {
            auto [data, length] = splitString(line, '\t');
            if (!data || length != 8)
            {
                //cout << "Database corruption or unexpected format on line " << (index+1) << ". Skipping line." << endl;
                delete[] data;
                continue;
            }

            
            int statusInt = stoi(data[7]);
            if (statusInt < 0 || statusInt > 3)
            {
                //cout << "Invalid delivery status in file line " << (index+1) << ". Skipping line." << endl;
                delete[] data;
                continue;
            }

            string ParcelId = data[0];
            string Sender = data[1];
            string Recipient = data[2];
            string Address = data[3];
            float weight = 0.0f;
            try { weight = stof(data[4]); } catch(...) {}
            int priority = 0;
            try { priority = stoi(data[5]); } catch(...) {}
            time_t DateCreated = 0;
            try { DateCreated = static_cast<time_t>(stoll(data[6])); } catch(...) {}
            DeliveryStatus status = static_cast<DeliveryStatus>(statusInt);

            ListStorage.push_back(make_unique<Parcel>(Parcel(ParcelId, Sender, Recipient, Address, weight, priority, DateCreated, status)));
            IndexTable[ParcelId] = prev(ListStorage.end());

            delete[] data;
            index++;
        }
        recordCount = index;
        IdCount = index;
    }

    int returnRecordCount() const { return recordCount; }

    
    const Parcel* getParcelById(const string& id) const
    {
        auto it = IndexTable.find(id);
        if (it == IndexTable.end())
            return nullptr;

        return it->second->get();
    }


    DataOperationResult addParcel(const Parcel& parcel)
    { //A parcel will be added to memeory, then it'd be owned by the main storage list. This allows for efficient inserts and removals at the middle of the list as well as the abilityi to transfer ownership to the undo stack. So the object doesn't have to be recreated in memory
        auto it = IndexTable.find(parcel.getId());
        if (it != IndexTable.end())
            return IDAlreadyPresent;

        
        ListStorage.push_back(make_unique<Parcel>(parcel));
        auto listIt = prev(ListStorage.end());
        IndexTable[parcel.getId()] = listIt;
        recordCount++;
        IdCount++;
        
        undoStack.push(DataOperation(Add, nullptr, listIt));
        while (!redoStack.empty()) redoStack.pop(); //When you make a new operation, the redostack should be emptied. This would also free up the deleted objects

        return Success;
    }

    DataOperationResult removeParcel(const string& id)
    {
        auto IndexIterator = IndexTable.find(id);
        if (IndexIterator == IndexTable.end()) return IDNotFound;

        auto listIterator = IndexIterator->second;

       
        auto nextIt = next(listIterator);

        // move ownership of parcel out of list
        unique_ptr<Parcel> removedParcel = move(*listIterator);

        // record remove operation with the insertion point (nextIt)
        undoStack.push(DataOperation(Remove, move(removedParcel), nextIt));

        
        ListStorage.erase(listIterator);
        IndexTable.erase(IndexIterator);

        
        while (!redoStack.empty()) redoStack.pop();
        recordCount--;
        return Success;
    }
 
    DataOperationResult UpdateParcel(const string& id, vector<update> updates,bool isDeliveryUpdate=false)
    {
        auto IndexIterator = IndexTable.find(id);
        if (IndexIterator == IndexTable.end()) return IDNotFound;

        auto listIt = IndexIterator->second;
        Parcel* parcel = listIt->get();

        
        for (auto &chg : updates)
        {
            switch (chg.targetField)
            {
                case SenderF:
                {
                    chg.PrevData = parcel->getSender();
                    parcel->setSender(get<string>(chg.NewData));
                    break;
                }
                case RecipientF:
                {
                    chg.PrevData = parcel->getRecipient();
                    parcel->setRecipient(get<string>(chg.NewData));
                    break;
                }
                case AddressF:
                {
                    chg.PrevData = parcel->getAddress();
                    parcel->setAddress(get<string>(chg.NewData));
                    break;
                }
                case WeightF:
                {
                    chg.PrevData = parcel->getWeight();
                    parcel->setWeight(get<float>(chg.NewData));
                    break;
                }
                case PriorityF:
                {
                    chg.PrevData = parcel->getPriority();
                    parcel->setPriority(get<int>(chg.NewData));
                    break;
                }
                case StatusF:
                {
                    auto deliveryStat = parcel->getDeliveryStatus();

                    if (get<DeliveryStatus>(chg.NewData) <= deliveryStat){return InvalidUpdate;} //Because of the Numbered Enum, I can ensure the updates are only made in one direction

                    chg.PrevData = deliveryStat;
                    parcel->setDeliveryStatus(get<DeliveryStatus>(chg.NewData));
                    break;
                }
            }
        }

        if (!isDeliveryUpdate)
        { //Only changes made on packages marked as pending are accepted
            undoStack.push(DataOperation(Update, move(updates), listIt));     
            while (!redoStack.empty()) redoStack.pop();
        }

        return Success;
    }

    DataOperationResult undo()
    {//Designed and Created by Me. However, slightly modified with AI
        if (undoStack.empty()) return OutOfBounds;

        DataOperation action = move(undoStack.top());
        undoStack.pop();

        switch (action.operationType)
        {
            case Add:
            {

                auto targetIt = action.location;
                
                if (targetIt != ListStorage.end())
                {
                    
                    auto nextIt = next(targetIt);
                    action.parcelData = move(*targetIt); 
                    ListStorage.erase(targetIt);             
                    action.location = nextIt;                
                }
                recordCount--;
                break;
            }

            case Remove:
            {
                
                if (action.parcelData)
                {
                    auto insertedIt = ListStorage.insert(action.location, move(action.parcelData));
                    
                    IndexTable[insertedIt->get()->getId()] = insertedIt;
                    action.location = insertedIt; 
                }
                recordCount++;
                break;
            }

            case Update:
            {
                
                auto targetIt = action.location;
                if (targetIt != ListStorage.end())
                {
                    Parcel* parcel = targetIt->get();
                    for (auto &u : action.updateData)
                    {
                        switch (u.targetField)
                        {
                            case SenderF:
                                parcel->setSender(get<string>(u.PrevData));
                                break;
                            case RecipientF:
                                parcel->setRecipient(get<string>(u.PrevData));
                                break;
                            case AddressF:
                                parcel->setAddress(get<string>(u.PrevData));
                                break;
                            case WeightF:
                                parcel->setWeight(get<float>(u.PrevData));
                                break;
                            case PriorityF:
                                parcel->setPriority(get<int>(u.PrevData));
                                break;
                            case StatusF:
                                parcel->setDeliveryStatus(get<DeliveryStatus>(u.PrevData));
                                break;
                        }
                    }
                }
                break;
            }
        }

        
        redoStack.push(move(action));
        return Success;
    }

    DataOperationResult redo()
    {//Designed and Created by Me. However, slightly modified with AI
        if (redoStack.empty())
            return OutOfBounds;

        DataOperation action = move(redoStack.top());
        redoStack.pop();

        switch (action.operationType)
        {
            case Add:
            {
                
                if (action.parcelData)
                {
                    auto insertedIt = ListStorage.insert(action.location, move(action.parcelData));
                    IndexTable[insertedIt->get()->getId()] = insertedIt;
                    action.location = insertedIt;
                }
                recordCount++;
                break;
            }

            case Remove:
            {
                
                if (!action.location._M_node) break;
                auto targetIt = action.location;

                
                auto nextIt = next(targetIt);

               
                action.parcelData = move(*targetIt);
                IndexTable.erase(action.parcelData->getId());
                ListStorage.erase(targetIt);

                
                action.location = nextIt;
                recordCount--;
                break;
            }

            case Update:
            {
                
                if (action.location != ListStorage.end())
                {
                    Parcel* parcel = action.location->get();
                    for (auto &u : action.updateData)
                    {
                        switch (u.targetField)
                        {
                            case SenderF:
                                parcel->setSender(get<string>(u.NewData));
                                break;
                            case RecipientF:
                                parcel->setRecipient(get<string>(u.NewData));
                                break;
                            case AddressF:
                                parcel->setAddress(get<string>(u.NewData));
                                break;
                            case WeightF:
                                parcel->setWeight(get<float>(u.NewData));
                                break;
                            case PriorityF:
                                parcel->setPriority(get<int>(u.NewData));
                                break;
                            case StatusF:
                                parcel->setDeliveryStatus(get<DeliveryStatus>(u.NewData));
                                break;
                        }
                    }
                }
                break;
            }

            default:
                break;
        }

        
        undoStack.push(move(action));
        return Success;
    }

    bool getStatus() const { return initialized; }

    void save()
    {
        ofstream out(filename, ios::trunc);
        if (!out) return;
        for (auto &ptr : ListStorage)
        {
            const Parcel* p = ptr.get();
            out << p->getId() << '\t'
                << p->getSender() << '\t'
                << p->getRecipient() << '\t'
                << p->getAddress() << '\t'
                << p->getWeight() << '\t'
                << p->getPriority() << '\t'
                << static_cast<long long>(p->getDateCreated()) << '\t'
                << static_cast<int>(p->getDeliveryStatus()) << '\n';
        }
        out.close();
    }

    vector<Parcel*> getAllParcels()
    {//AI-Gnerated function
        vector<Parcel*> result;
        result.reserve(ListStorage.size());
        for (auto &u : ListStorage) result.push_back(u.get());
        return result;
    }

};


enum Vehicles
{
    Bike=0,Car=1,Truck=2
};

struct DeliveryInfo
{
    int DeliveryNumber;
    int ParcelsDelivered;
    int TotalParcels;
    float totalWeight;
    set<string> Locations;
    vector<string> ParcelIds;

    DeliveryInfo(int DeliveryNumber,int TotalParcels)
    {
        this->DeliveryNumber = DeliveryNumber;
        this->ParcelsDelivered = 0;
        this->totalWeight = 0.0;
        this ->TotalParcels = TotalParcels;
    }
};

string CreateParcel(TextBasedStorage& store, const string& sender, const string& recipient, const string& address, int priority, float weight)
{
    //Ai-Assited Function
    auto sanitize = [](string s) {
        for (auto& ch : s) {
            if (isspace(ch)) ch = '-';
        }
        return s;
    };

    string senderPart = sanitize(sender.substr(0, min<size_t>(3, sender.size())));
    string locationPart = sanitize(address.substr(0, min<size_t>(3, address.size())));

    int count = store.IdCount;

    
    string parcelId = "PAR-" + senderPart + "-" + locationPart + "-" + to_string(count);

    
    Parcel newParcel(parcelId, sender, recipient, address, weight, priority);

    
    auto result = store.addParcel(newParcel);

    if (result != Success)
    {
        //cout << "Failed to add parcel. Error code: " << result << "\n";
        return "ERR";
    }
    return parcelId;
}

class DeliveryVehicle
{//Class designed and Created by Me. Most functions are human made.
public:
    string Name;
    Vehicles vehicleType;
    int Capacity;
    deque<string> ParcelIds;
    deque<DeliveryInfo> Deliveries;
    TextBasedStorage& store;
    bool isDelivering;
    map<Vehicles, deque<DeliveryVehicle*>>& VehicleFleet;

    DeliveryVehicle(string Name, Vehicles vehicleType, TextBasedStorage& store,map<Vehicles, deque<DeliveryVehicle*>>& fleet)
        : Name(Name), vehicleType(vehicleType), store(store), VehicleFleet(fleet)
    {
        isDelivering = false;
        if (vehicleType == Bike) Capacity = 2;
        else if (vehicleType == Car) Capacity = 5;
        else if (vehicleType == Truck) Capacity = 10;
    }

    void LoadParcel(string Id, string Location)
    {
        if (isDelivering) return;
        if (ParcelIds.size() >= Capacity) return;

        vector<update> changes;
        changes.emplace_back(StatusF, AssignedToVehicle);
        auto updateResponse = store.UpdateParcel(Id, changes, true);
        if (updateResponse == Success) {
            ParcelIds.push_back(Id);
        }
        if (ParcelIds.size() == Capacity) BeginDelivery();
    }

    void BeginDelivery()
    {
        if (ParcelIds.empty() || isDelivering) return;

        isDelivering = true;
        vector<update> AssignmentChange;
        AssignmentChange.emplace_back(StatusF, Shipped);
        for (string Id : ParcelIds)
            store.UpdateParcel(Id, AssignmentChange, true);

        DeliveryInfo deliveryStats = { (int)Deliveries.size() + 1, (int)ParcelIds.size() };
        Deliveries.push_back(deliveryStats);

        thread([this]() {
            //AI-Assisted/Modified Code
            while (!ParcelIds.empty()) {
                this_thread::sleep_for(chrono::seconds(Capacity));
                string parcelId = ParcelIds.front();
                ParcelIds.pop_front();

                vector<update> statusChange;
                statusChange.emplace_back(StatusF, Delivered);
                auto result = store.UpdateParcel(parcelId, statusChange, true);

                if (result == Success) {
                    auto DeliveredParcel = store.getParcelById(parcelId);
                    Deliveries.back().Locations.insert(DeliveredParcel->getAddress());
                    Deliveries.back().ParcelsDelivered++;
                    Deliveries.back().ParcelIds.push_back(parcelId);
                    Deliveries.back().totalWeight += DeliveredParcel->getWeight();
                }
            }

            isDelivering = false;
            VehicleFleet[vehicleType].push_back(this);
        }).detach();
    }

    tuple<vector<DeliveryInfo>, int, float> DisplayDeliverySummaries() const
    {
        vector<DeliveryInfo> summaries;
        int totalPackages = 0;
        float totalWeight = 0.0f;

        for (const auto& delivery : Deliveries)
        {
            summaries.push_back(delivery);
            totalPackages += delivery.ParcelsDelivered;
            totalWeight += delivery.totalWeight;
        }
        return {summaries, totalPackages, totalWeight};
    }
};

tuple<optional<string>,int> AddParcelScreen(TextBasedStorage& store) {

    //Function is AI-Generated
    string sender;
    string senderPlaceholder = "Sender";

    string recipient;
    string recipientPlaceholder = "Recipient";

    string address;
    string addressPlaceholder = "Address";

    string priorityStr;
    string weightStr;

    int parcelPriority;
    
    auto screen = ScreenInteractive::FitComponent();

    
    auto senderInput = Input(&sender, senderPlaceholder);
    auto recipientInput = Input(&recipient, recipientPlaceholder);
    auto addressInput = Input(&address, addressPlaceholder);
    auto priorityInput = Input(&priorityStr, "Priority (1-10)");
    auto weightInput = Input(&weightStr, "Weight (kg)");

    
    string toggle_state = "Add";
    int addSelected = 0;
    vector<string> addOptions = {"Add", "Cancel"};
    auto toggle = Toggle(&addOptions, &addSelected);


    
    auto container = Container::Vertical({senderInput,recipientInput,addressInput,priorityInput,weightInput,toggle,});

    optional<string> resultId;

    auto renderer = Renderer(container, [&] {
        return vbox({
            window(text("Add New Parcel") | bold | center,
                   vbox({
                       senderInput->Render(),
                       recipientInput->Render(),
                       addressInput->Render(),
                       priorityInput->Render(),
                       weightInput->Render(),
                       separator(),
                       toggle->Render() | center,
                   }) | vcenter | frame),
        }) | border | center;
    });

    
    renderer |= CatchEvent([&](Event e) {
    if (e == Event::Return) {
        if (addSelected == 0) {
           
            if (sender.empty() || recipient.empty() || address.empty() ||
                priorityStr.empty() || weightStr.empty()) {
                
                cout << "⚠️  Please fill in all fields before adding.\n";
                return true;  // handled (don’t exit)
            }

            try {
                int priority = std::stoi(priorityStr);
                float weight = std::stof(weightStr);
                parcelPriority = priority;
                if (priority < 0 || weight <= 0) {
                    cout << "⚠️  Invalid values for priority or weight.\n";
                    return true;
                }

                resultId = CreateParcel(store, sender, recipient, address, priority, weight);
                screen.Exit();
            } 
            catch (...) {
                cout << "⚠️  Invalid numeric input.\n";
                return true;
            }
        } 
        else {
            resultId = std::nullopt;
            screen.Exit();
        }
        return true;
    }

    if (e == Event::Escape) {
        resultId = std::nullopt;
        screen.Exit();
        return true;
    }

    return false;
});


    
    screen.Loop(renderer);
    return {resultId,parcelPriority};
}

tuple<bool, int> UpdateParcelScreen(TextBasedStorage& store, const string& parcelId)
{//Largely AI-Generated. However, Human modified

    auto parcel = store.getParcelById(parcelId);
    if (!parcel) return {false, 0};

    if (parcel->getDeliveryStatus() != Pending) return {false, parcel->getPriority()};

    string sender = parcel->getSender();
    string recipient = parcel->getRecipient();
    string address = parcel->getAddress();
    string priorityStr = to_string(parcel->getPriority());
    string weightStr = to_string(parcel->getWeight());

    auto screen = ScreenInteractive::FitComponent();

    auto senderInput = Input(&sender, "Sender");
    auto recipientInput = Input(&recipient, "Recipient");
    auto addressInput = Input(&address, "Address");
    auto priorityInput = Input(&priorityStr, "Priority (1-10)");
    auto weightInput = Input(&weightStr, "Weight (kg)");
    int chosen = 0;
    vector<string> opts = {"Save", "Cancel"};
    auto toggle = Toggle(&opts, &chosen);

    auto container = Container::Vertical({
        senderInput, recipientInput, addressInput, priorityInput, weightInput, toggle
    });

    bool saved = false;
    int newPriority = parcel->getPriority();

    auto renderer = Renderer(container, [&] {
        return vbox({
            window(text("Edit Parcel (Pending only)") | bold | center,
                vbox({
                    senderInput->Render(),
                    recipientInput->Render(),
                    addressInput->Render(),
                    priorityInput->Render(),
                    weightInput->Render(),
                    separator(),
                    toggle->Render() | center
                }) | vcenter | frame
            ),
            text("Press Enter to confirm. ESC to cancel.") | dim | center
        }) | border | center;
    });

    renderer |= CatchEvent([&](Event e) {
        if (e == Event::Return) {
            if (chosen == 0) {
                // Validate
                if (sender.empty() || recipient.empty() || address.empty() ||
                    priorityStr.empty() || weightStr.empty()) {
                    return true;
                }
                try {
                    int pr = stoi(priorityStr);
                    float w = stof(weightStr);

                    vector<update> changes;
                    if (sender != parcel->getSender())
                        changes.emplace_back(SenderF, sender);
                    if (recipient != parcel->getRecipient())
                        changes.emplace_back(RecipientF, recipient);
                    if (address != parcel->getAddress())
                        changes.emplace_back(AddressF, address);
                    if (abs(w - parcel->getWeight()) > 1e-6)
                        changes.emplace_back(WeightF, w);
                    if (pr != parcel->getPriority())
                        changes.emplace_back(PriorityF, pr);

                    if (!changes.empty()) {
                        auto res = store.UpdateParcel(parcelId, changes, false);
                        if (res == Success) {
                            saved = true;
                            newPriority = pr;
                        }
                    }
                } catch (...) {
                    // ignore invalid numeric
                }
            }
            screen.Exit();
            return true;
        }
        if (e == Event::Escape) {
            screen.Exit();
            return true;
        }
        return false;
    });

    screen.Loop(renderer);
    return {saved, newPriority};
}

void ViewParcelDetailsScreen(TextBasedStorage& store, const string& parcelId) {
    auto screen = ScreenInteractive::TerminalOutput();

    auto parcel = store.getParcelById(parcelId);

    auto renderer = Renderer([&] {
        return vbox({
            window(
                text("Parcel Details") | bold | center,
                vbox({
                    text("ID: " + parcel->getId()),
                    text("Sender: " + parcel->getSender()),
                    text("Recipient: " + parcel->getRecipient()),
                    text("Address: " + parcel->getAddress()),
                    text("Priority: " + to_string(parcel->getPriority())),
                    text("Weight: " + to_string(parcel->getWeight()) + "kg"),
                    text("Status: " + parcel->getReadableDeliveryStatus()),
                }) | vcenter
            ),
            separator(),
            text("Press [q] to return") | center | dim
        }) | border | center;
    });

    auto event_handler = CatchEvent(renderer, [&](Event e) {
        if (e == Event::Character('q') || e == Event::Escape) {
            screen.Exit();
            return true;
        }
        return false;
    });

    screen.Loop(event_handler);
}

auto GetPriorityBucket = [](int priority) -> int {
    if (priority >= 1 && priority <= 3) return 0;
    if (priority >= 4 && priority <= 7) return 1;
    if (priority >= 8 && priority <= 10) return 2;
    return 1; // default to medium
};
using FleetMap = map<Vehicles, deque<DeliveryVehicle*>>;
int MainMenu()
{
    auto menuScreen = ScreenInteractive::TerminalOutput();
    vector<string> menuOptions = {"Add A Parcel","View Pending Parcels","View All Parcels","Vehicles","View Delivery Records","Undo","Redo","Dispatch Pending","Quit"};
    int selected = 0;
    auto menu = Menu(&menuOptions,&selected);
    auto layout = Renderer(menu, [&] {
        return vbox({
            window(
                text(" Jumia Logistics Parcel Management System ") | bold | center,
                text("Welcome to your terminal dashboard") | dim | center
            ) | color(Color::Yellow),
            window(
                text(" Main Menu ") | bold | center,
                menu->Render() | frame | vcenter
            ) | size(WIDTH, GREATER_THAN, 40) | center
        }) | border | center;
    });
    
    
    layout |= CatchEvent([&](Event event) {
        if (event == Event::Character('\n')) 
        { 
            menuScreen.Exit();
            return true;
        }
        return false;
        });
    
    menuScreen.Loop(layout);
    return selected;
    
}

optional<string> ViewPendingParcelsScreen(TextBasedStorage& store,list<string> (&ParcelWaitingQueues)[3],map<string, list<string>::iterator>& RecycleBin)
{
    auto screen = ScreenInteractive::TerminalOutput();

    vector<string> allParcelIds;
    vector<int> separators;
    const vector<string> priorityLabels = {"Low Priority (1–3)", "Medium Priority (4–7)", "High Priority (8–10)"};

    for (int i = 0; i < 3; ++i) {
        separators.push_back((int)allParcelIds.size());
        for (const auto& id : ParcelWaitingQueues[i])
            allParcelIds.push_back(id);
    }

    if (allParcelIds.empty()) allParcelIds.push_back("(No Parcels Found)");

    int selected = 0;
    auto menu = Menu(&allParcelIds, &selected);

    auto renderer = Renderer(menu, [&] {
        vector<Element> items;
        int label_index = 0;
        for (int i = 0; i < (int)allParcelIds.size(); ++i) {
            if (label_index < (int)separators.size() && i == separators[label_index]) {
                items.push_back(separator());
                items.push_back(text(priorityLabels[label_index]) | bold);
                items.push_back(separator());
                label_index++;
            }

            auto is_selected = (i == selected);
            items.push_back(text(allParcelIds[i]) | (is_selected ? inverted : nothing));
        }

        return vbox({
            window(
                text("Pending Parcels") | bold | center,
                vbox(move(items)) | frame | vscroll_indicator
            ),
            separator(),
            text("↑↓ to move  |  [Enter] to select  |  [q] to quit") | center | dim
        }) | border | center;
    });

    optional<string> selectedParcel = nullopt;

    auto event_handler = CatchEvent(renderer, [&](Event e) {
        if (e == Event::Return && !allParcelIds.empty() && allParcelIds[0] != "(No Parcels Found)") {
            string chosenId = allParcelIds[selected];
            screen.Exit();

            
            auto subScreen = ScreenInteractive::TerminalOutput();
            vector<string> actions = {"View Package", "Update Package", "Delete Package", "Back"};
            int actionSelected = 0;
            auto actionMenu = Menu(&actions, &actionSelected);

            auto actionRenderer = Renderer(actionMenu, [&] {
                return vbox({
                    window(
                        text("Actions for " + chosenId) | bold | center,
                        vbox({
                            actionMenu->Render() | center
                        })
                    ),
                    text("↑↓ to move  |  [Enter] to confirm  |  [q] to cancel") | center | dim
                }) | border | center;
            });

            auto subHandler = CatchEvent(actionRenderer, [&](Event ev) {
                if (ev == Event::Return) {
                    if (actionSelected == 0) { // View
                        subScreen.Exit();
                        ViewParcelDetailsScreen(store, chosenId);
                    }
                    else if (actionSelected == 1) { // Update
                    subScreen.Exit();

                    auto [updated, newPriority] = UpdateParcelScreen(store, chosenId);

                    if (updated) {
                        // If priority changed, we may need to move parcel between queues
                        auto currentParcel = store.getParcelById(chosenId);
                        if (currentParcel && currentParcel->getDeliveryStatus() == Pending) {
                            int oldPriority = -1;
                            int queueIdx = -1;
                            for (int i = 0; i < 3; ++i) {
                                auto it = find(ParcelWaitingQueues[i].begin(), ParcelWaitingQueues[i].end(), chosenId);
                                if (it != ParcelWaitingQueues[i].end()) {
                                    oldPriority = GetPriorityBucket(currentParcel->getPriority()); // You'll need this helper
                                    queueIdx = i;
                                    break;
                                }
                            }

                            int newQueueIdx = GetPriorityBucket(newPriority);

                            if (queueIdx != -1 && newQueueIdx != queueIdx) {
                                // Remove from old queue
                                ParcelWaitingQueues[queueIdx].erase(
                                    find(ParcelWaitingQueues[queueIdx].begin(), ParcelWaitingQueues[queueIdx].end(), chosenId)
                                );
                                // Insert into correct new queue (maintain order?)
                                auto& targetQueue = ParcelWaitingQueues[newQueueIdx];
                                targetQueue.push_back(chosenId); // or insert in sorted position if needed
                            }
                        }

                        // Show success message
                        auto confirmScreen = ScreenInteractive::TerminalOutput();
                        auto confirmUI = Renderer([] {
                            return vbox({
                                text("Parcel Updated Successfully!") | color(Color::Green) | bold | center,
                                text("Press [q] to return.") | dim | center
                            }) | border | center;
                        });
                        auto confirmHandler = CatchEvent(confirmUI, [&](Event c) {
                            if (c == Event::Character('q') || c == Event::Escape) {
                                confirmScreen.Exit();
                                return true;
                            }
                            return false;
                        });
                        confirmScreen.Loop(confirmHandler);
                    }
                }
                    else if (actionSelected == 2) { // Delete
                        subScreen.Exit();

                        
                        for (int i = 0; i < 3; ++i) {
                            auto it = find(ParcelWaitingQueues[i].begin(), ParcelWaitingQueues[i].end(), chosenId);
                            if (it != ParcelWaitingQueues[i].end()) {
                                
                                auto nextIt = next(it);
                                RecycleBin[chosenId] = nextIt;
                                ParcelWaitingQueues[i].erase(it);

            
                                store.removeParcel(chosenId); // Delete from store
                                break;
                            }
                        }

                        // Confirmation screen
                        auto confirmScreen = ScreenInteractive::TerminalOutput();
                        auto confirmUI = Renderer([] {
                            return vbox({
                                text("Parcel Deleted Successfully!") | color(Color::Green) | bold | center,
                                text("Press [q] to return.") | dim | center
                            }) | border | center;
                        });
                        auto confirmHandler = CatchEvent(confirmUI, [&](Event c) {
                            if (c == Event::Character('q') || c == Event::Escape) {
                                confirmScreen.Exit();
                                return true;
                            }
                            return false;
                        });
                        confirmScreen.Loop(confirmHandler);
                    }
                    else if (actionSelected == 3) {
                        subScreen.Exit();
                    }
                    return true;
                }

                if (ev == Event::Character('q') || ev == Event::Escape) {
                    subScreen.Exit();
                    return true;
                }

                return false;
            });

            subScreen.Loop(subHandler);
            return true;
        }

        if (e == Event::Character('q') || e == Event::Escape) {
            screen.Exit();
            return true;
        }

        return false;
    });

    screen.Loop(event_handler);

    return selectedParcel;
}




// View all vehicles and select to view delivery history
void ViewVehiclesScreen(map<Vehicles, deque<DeliveryVehicle*>>& fleet)
{
    auto screen = ScreenInteractive::TerminalOutput();


    vector<string> items;
    vector<int> typeIndex; 
    auto pushHeader = [&](const string& label) {
        typeIndex.push_back(-1);
        items.push_back("== " + label + " ==");
    };
    for (int t = Bike; t <= Truck; ++t) {
        pushHeader(t == Bike ? "Bikes" : t == Car ? "Cars" : "Trucks");
        for (auto v : fleet[(Vehicles)t]) {
            typeIndex.push_back(t);
            items.push_back(v->Name + (v->isDelivering ? " [Delivering]" : " [Idle]"));
        }
    }
    if (items.empty()) items.push_back("(No vehicles)");

    int selected = 0;
    auto menu = Menu(&items, &selected);

    auto renderer = Renderer(menu, [&] {
        vector<Element> els;
        for (int i = 0; i < (int)items.size(); ++i) {
            bool sel = (i == selected);
            if (typeIndex[i] == -1) {
                els.push_back(separator());
                els.push_back(text(items[i]) | bold);
                els.push_back(separator());
            } else {
                els.push_back(text(items[i]) | (sel ? inverted : nothing));
            }
        }
        return vbox({
            window(text("Fleet") | bold | center,
                vbox(els) | frame | vscroll_indicator
            ),
            separator(),
            text("Enter to view delivery history. q to return.") | dim | center
        }) | border | center;
    });

    auto event_handler = CatchEvent(renderer, [&](Event e) {
        if (e == Event::Return) {
            int idx = selected;
            if (typeIndex[idx] != -1) {
                // get vehicle pointer
                int countHeaders = 0;
                int cur = 0;
                for (int t = Bike; t <= Truck; ++t) {
                    cur++; // header
                    for (auto v : fleet[(Vehicles)t]) {
                        if (cur == idx) {
                            // show this vehicle's history
                            auto screen2 = ScreenInteractive::TerminalOutput();
                            auto vehicle = v;
                            auto render2 = Renderer([&] {
                                auto [records, totalPacks, totalWeight] = vehicle->DisplayDeliverySummaries();
                                vector<Element> lines;
                                lines.push_back(text("Vehicle: " + vehicle->Name + (vehicle->isDelivering ? " [Delivering]" : " [Idle]")) | bold);
                                lines.push_back(separator());
                                lines.push_back(text("Total parcels delivered: " + to_string(totalPacks)));
                                lines.push_back(text("Total weight delivered: " + to_string(totalWeight)));
                                lines.push_back(separator());
                                for (auto &d : records) {
                                    lines.push_back(text("Delivery #" + to_string(d.DeliveryNumber) + " - " + to_string(d.ParcelsDelivered) + "/" + to_string(d.TotalParcels)));
                                }
                                return vbox({
                                    window(text("Delivery history") | bold | center,
                                        vbox(lines) | frame | vscroll_indicator
                                    ),
                                    text("q to return") | dim | center
                                }) | border | center;
                            });
                            auto handler2 = CatchEvent(render2, [&](Event e2) {
                                if (e2 == Event::Character('q') || e2 == Event::Escape) {
                                    screen2.Exit();
                                    return true;
                                }
                                return false;
                            });
                            screen2.Loop(handler2);
                            return true;
                        }
                        cur++;
                    }
                }
            }
            return false;
        }
        if (e == Event::Character('q') || e == Event::Escape) {
            screen.Exit();
            return true;
        }
        return false;
    });

    screen.Loop(event_handler);
}

void ViewDeliveryRecordsScreen(map<Vehicles, deque<DeliveryVehicle*>>& fleet)
{
    auto screen = ScreenInteractive::TerminalOutput();

    auto renderer = Renderer([&] {
        int totalParcels = 0;
        float totalWeight = 0.0f;
        vector<Element> lines;

        for (int t = Bike; t <= Truck; ++t) {
            for (auto v : fleet[(Vehicles)t]) {
                auto [records, pcount, pweight] = v->DisplayDeliverySummaries();
                totalParcels += pcount;
                totalWeight += pweight;

                string status = v->isDelivering ? " [Delivering]" : " [Idle]";
                lines.push_back(text(v->Name + status + " -> " +
                                     to_string(pcount) + " parcels, " +
                                     to_string(pweight) + " kg"));
            }
        }

        lines.push_back(separator());
        lines.push_back(text("Total Delivered: " + to_string(totalParcels) +
                             " parcels | " + to_string(totalWeight) + " kg"));

        return vbox({
            window(text(" Aggregated Delivery Records ") | bold | center,
                   vbox(lines) | frame | vscroll_indicator),
            text("Press [q] to return") | dim | center
        }) | border | center;
    });

    auto handler = CatchEvent(renderer, [&](Event e) {
        if (e == Event::Character('q') || e == Event::Escape) {
            screen.Exit();
            return true;
        }
        return false;
    });

    screen.Loop(handler);
}

void ExitAndSave(TextBasedStorage& store)
{
    store.save();

    exit(0);
}

void AutoAssignPendingToVehicles(TextBasedStorage& store,list<string> (&ParcelWaitingQueues)[3],map<Vehicles, deque<DeliveryVehicle*>>& VehicleFleet,deque<string>& LoadingQueue)
{
    for (int q = 2; q >= 0; --q)
    {
        while (!ParcelWaitingQueues[q].empty())
        {
            
            DeliveryVehicle* vehicle = nullptr;
            Vehicles assignedType = Bike;
            for (int t = Bike; t <= Truck; ++t)
            {
                if (!VehicleFleet[(Vehicles)t].empty()) {
                    vehicle = VehicleFleet[(Vehicles)t].front();
                    VehicleFleet[(Vehicles)t].pop_front();
                    assignedType = (Vehicles)t;
                    break;
                }
            }
            if (!vehicle) break;

            
            while (!ParcelWaitingQueues[q].empty() && (int)vehicle->ParcelIds.size() < vehicle->Capacity)
            {
                string id = ParcelWaitingQueues[q].front();
                ParcelWaitingQueues[q].pop_front();
                vehicle->LoadParcel(id, store.getParcelById(id)->getAddress());
            }

            if (!vehicle->ParcelIds.empty())
                vehicle->BeginDelivery();
        }
    }


    if (!LoadingQueue.empty()) {
        deque<string> temp;
        while (!LoadingQueue.empty()) {
            string id = LoadingQueue.front();
            LoadingQueue.pop_front();

            DeliveryVehicle* v = nullptr;
            for (int t = Bike; t <= Truck; ++t) {
                if (!VehicleFleet[(Vehicles)t].empty()) {
                    v = VehicleFleet[(Vehicles)t].front();
                    VehicleFleet[(Vehicles)t].pop_front();
                    break;
                }
            }

            if (v) {
                v->LoadParcel(id, store.getParcelById(id)->getAddress());
                if ((int)v->ParcelIds.size() == v->Capacity)
                    v->BeginDelivery();
            } else {
                temp.push_back(id);
            }
        }
        LoadingQueue = temp;
    }
}

int main()
{
    TextBasedStorage store;

    FleetMap VehicleFleet;
    auto Ecto1 = DeliveryVehicle("Ecto-1", Car, store, VehicleFleet);
    auto Ecto2 = DeliveryVehicle("Ecto-2", Car, store, VehicleFleet);
    auto GhostCycle = DeliveryVehicle("GhostCycle", Bike, store, VehicleFleet);
    auto PhantomBike = DeliveryVehicle("Phantom-Bike", Bike, store, VehicleFleet);
    auto OptimusPrime = DeliveryVehicle("Optimus-Prime", Truck, store, VehicleFleet);
    auto Megatron = DeliveryVehicle("Megatron", Truck, store, VehicleFleet);

    
    VehicleFleet[Bike].push_back(&GhostCycle);
    VehicleFleet[Bike].push_back(&PhantomBike);
    VehicleFleet[Car].push_back(&Ecto1);
    VehicleFleet[Car].push_back(&Ecto2);
    VehicleFleet[Truck].push_back(&OptimusPrime);
    VehicleFleet[Truck].push_back(&Megatron);

    
    list<string> ParcelWaitingQueues[3];
    deque<string> LoadingQueue;
    map<string,list<string>::iterator> RecycleBin;

    
    auto all = store.getAllParcels();
    for (auto p : all) {
        if (!p) continue;
        auto status = p->getDeliveryStatus();
        if (status == Pending) {
            int pr = p->getPriority();
            if (pr <= 3) ParcelWaitingQueues[0].push_back(p->getId());
            else if (pr <= 7) ParcelWaitingQueues[1].push_back(p->getId());
            else ParcelWaitingQueues[2].push_back(p->getId());
        } else if (status == AssignedToVehicle) {
            
            bool assigned = false;
            for (int t = Bike; t <= Truck && !assigned; ++t) {
                for (auto v : VehicleFleet[(Vehicles)t]) {
                    if ((int)v->ParcelIds.size() < v->Capacity) {
                        v->ParcelIds.push_back(p->getId());
                        assigned = true;
                        break;
                    }
                }
            }
            if (!assigned) {
                LoadingQueue.push_back(p->getId());
            }
        } else {
            // shipped/delivered -> ignore in pending queues
        }
    }

    bool running = true;
    while (running)
    {
        int option = MainMenu(); 
        switch (option)
        {
            case 0: {
                auto [parcelId, priority] = AddParcelScreen(store);
                if (parcelId) {
                    if (priority <= 3) ParcelWaitingQueues[0].push_back(*parcelId);
                    else if (priority <= 7) ParcelWaitingQueues[1].push_back(*parcelId);
                    else ParcelWaitingQueues[2].push_back(*parcelId);
                }
                break;
                AutoAssignPendingToVehicles(store, ParcelWaitingQueues, VehicleFleet, LoadingQueue); 
            }

            case 1: { 
                optional<string> sel = ViewPendingParcelsScreen(store, ParcelWaitingQueues, RecycleBin);
                break;
            }

            case 2: {
                auto screen = ScreenInteractive::TerminalOutput();
                auto allp = store.getAllParcels();
                vector<Element> els;
                for (auto p : allp) {
                    if (!p) continue;
                    els.push_back(text(p->displayInformation()));
                    els.push_back(separator());
                }
                auto renderer = Renderer([&] {
                    return vbox({
                        window(text("All Parcels") | bold | center,
                               vbox(els) | frame | vscroll_indicator),
                        text("q to return") | dim | center
                    }) | border | center;
                });
                auto handler = CatchEvent(renderer, [&](Event e) {
                    if (e == Event::Character('q') || e == Event::Escape) { screen.Exit(); return true; }
                    return false;
                });
                screen.Loop(handler);
                break;
            }

            case 3: {
                ViewVehiclesScreen(VehicleFleet);
                break;
            }

            case 4: {
                ViewDeliveryRecordsScreen(VehicleFleet);
                break;
            }

            case 8: {
                ExitAndSave(store);
                break;
            }

            case 5: {
                store.undo();
                for (int i = 0; i < 3; ++i) ParcelWaitingQueues[i].clear();
                LoadingQueue.clear();
                auto all2 = store.getAllParcels();
                for (auto p : all2){
                    if (!p) continue;
                    if (p->getDeliveryStatus() == Pending) {
                        int pr = p->getPriority();
                        if (pr <= 3) ParcelWaitingQueues[0].push_back(p->getId());
                        else if (pr <= 7) ParcelWaitingQueues[1].push_back(p->getId());
                        else ParcelWaitingQueues[2].push_back(p->getId());
                    } else if (p->getDeliveryStatus() == AssignedToVehicle) {
                        LoadingQueue.push_back(p->getId());
                    }
                }
                break;
            }

            case 6: {
                store.redo();
                for (int i = 0; i < 3; ++i) ParcelWaitingQueues[i].clear();
                LoadingQueue.clear();
                auto all2 = store.getAllParcels();
                for (auto p : all2){
                    if (!p) continue;
                    if (p->getDeliveryStatus() == Pending) {
                        int pr = p->getPriority();
                        if (pr <= 3) ParcelWaitingQueues[0].push_back(p->getId());
                        else if (pr <= 7) ParcelWaitingQueues[1].push_back(p->getId());
                        else ParcelWaitingQueues[2].push_back(p->getId());
                    } else if (p->getDeliveryStatus() == AssignedToVehicle) {
                        LoadingQueue.push_back(p->getId());
                    }
                }
                break;
            }

            case 7:{
                AutoAssignPendingToVehicles(store, ParcelWaitingQueues, VehicleFleet, LoadingQueue);
            }
            default:
                
                break;
        }
    }

    return 0;
}
