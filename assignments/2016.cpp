#include <iostream>
#include <vector>
#include <string>
#include <cstdlib>
using namespace std;

const char *&phrase(){
    static const char *name = "Micheal Bolton";

    cout << "At least your name's not " << name << ".\n";

    return name;
}

int main(){

    phrase();   //print "At least your name is not Micheal Bolton"
    
    phrase() = "Joanna";    //print "At least your name is not Micheal Bolton"

    cout << ( phrase() = string("Samir Nagheenanajar").c_str());    
}
