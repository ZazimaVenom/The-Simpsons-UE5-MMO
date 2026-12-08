// Included inside DreamTown. Stable lot numbers keep old layouts, building
// selections and rally targets intact. Each new survey adds the east column
// followed by the south row. Coordinates do not change on a later purchase.
inline constexpr int MaxExpansion=3, MaxSide=Side+MaxExpansion, MaxPlots=MaxSide*MaxSide;
inline constexpr int LandCost(int expansion)
{
    return expansion==0?12:expansion==1?25:expansion==2?45:0;
}
inline constexpr int Lot(int x,int y)
{
    if(x<0 || x>=MaxSide || y<0 || y>=MaxSide) return -1;
    if(x<Side && y<Side) return y*Side+x;
    const int edge=x>y?x:y;
    return edge*edge+(x>y?y:edge+x);
}
inline constexpr int EdgeOf(int p) { return p<36?5:p<49?6:7; }
inline constexpr int Col(int p)
{
    if(p<0 || p>=MaxPlots) return -1;
    if(p<Plots) return p%Side;
    const int e=EdgeOf(p), i=p-e*e;
    return i<e?e:i-e;
}
inline constexpr int Row(int p)
{
    if(p<0 || p>=MaxPlots) return -1;
    if(p<Plots) return p/Side;
    const int e=EdgeOf(p), i=p-e*e;
    return i<e?i:e;
}
template<class T> inline constexpr int SideOf(const T& t)
{
    return t.expansion>=0 && t.expansion<=MaxExpansion?Side+t.expansion:0;
}
template<class T> inline constexpr int Lots(const T& t)
{
    const int n=SideOf(t);
    return n*n;
}
template<class T> inline constexpr bool OpenLot(const T& t,int p) { return p>=0 && p<Lots(t); }
template<class T> inline bool Expand(T& t,int expected)
{
    const int cost=LandCost(expected);
    if(expected!=t.expansion || !cost || t.donuts<cost) return false;
    t.donuts-=cost;
    ++t.expansion;
    return true;
}
static_assert(Lot(4,4)==24 && Lot(5,0)==25 && Lot(5,5)==35 && Lot(7,7)==63);
