// Append-only extension. No engine handles and no pointers in the save.
struct Dispatch {
    H narrator{};
    Minute opened{},due{},finished{};
    int step{},stance{},choice{},voice=-1,variant{};
    char signature[56]{};
    bool valid()const{
        return step>=0&&step<=4&&stance>=0&&stance<=1&&choice>=0&&choice<=1&&
               voice>=-1&&voice<=2&&signature[55]==0&&opened>=0&&opened<=1000000000&&
               due>=0&&due<=1000001500&&finished>=0&&finished<=1000000000;
    }
};
struct TownDiary {
    Dispatch pages[19]{};
    H invitedCase[19]{},lastColumn[19]{};
    Minute caseDue[19]{};
    int reconciled{},backfilled{},paperNo{},recentCase{},outcomeCount{};
    Minute lastGathering{};
    unsigned serial{},arrivals[19]{};
    int latest=-1,afterCare{},revision{},lastRead=-1;
    Minute nextCare{};
    int recent[16]{},index{};
    bool valid()const{
        if(latest< -1||latest>18||lastRead< -1||lastRead>18||index<0||index>=16||afterCare<0||afterCare>100)return false;
        for(auto& d:pages)if(!d.valid())return false;
        for(int id:recent)if(id<0||id>=2432)return false;
        return true;
    }
    void remember(int line){recent[index]=line;index=(index+1)%16;++serial;}
    bool heard(int line)const{for(int id:recent)if(id==line)return true;return false;}
};
