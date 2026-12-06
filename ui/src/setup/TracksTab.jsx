import Sidebar from "./Sidebar";
import MainContent from "./MainContent";
import { useAppContext } from "../AppProvider";

export default function TracksTab() {

  const { state : { app, setup : { scanResult } } } = useAppContext();
  
  return (
    <>
      {app.mode !== "archipelago" && scanResult.installType === "launcher" && (
          <Sidebar />
      )}      
      <MainContent />
    </>
  );
}