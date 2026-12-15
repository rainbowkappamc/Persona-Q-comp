// Import reviewed startup and constructor-entry labels from config/symbols.csv.
// Run in an ARM little-endian 32-bit Ghidra project loaded from reference.elf.
//@category PersonaQ
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.lang.Register;
import ghidra.program.model.symbol.SourceType;
import java.io.File;
import java.math.BigInteger;
import java.nio.file.Files;
import java.util.List;
public class ImportPQSymbols extends GhidraScript {
    @Override public void run() throws Exception {
        String[] args=getScriptArgs();
        File csv=args.length>0?new File(args[0]):askFile("Select config/symbols.csv","Open");
        List<String> rows=Files.readAllLines(csv.toPath());
        Register thumb=currentProgram.getProgramContext().getRegister("TMode");
        if(thumb==null) throw new IllegalStateException("ARM language with TMode required");
        for(int i=1;i<rows.size();i++) {
            if(monitor.isCancelled())break;
            String[] row=rows.get(i).split(",");
            Address a=toAddr(Long.decode(row[0]));
            currentProgram.getProgramContext().setValue(thumb,a,a,row[1].equals("thumb")?BigInteger.ONE:BigInteger.ZERO);
            createLabel(a,row[2],true,SourceType.USER_DEFINED);
            disassemble(a);
            if(getFunctionAt(a)==null) createFunction(a,row[2]);
        }
        println("Imported "+(rows.size()-1)+" entry records; review inferred function boundaries.");
    }
}
